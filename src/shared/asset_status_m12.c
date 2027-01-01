#if !defined(_WIN32) && !defined(_DEFAULT_SOURCE)
#define _DEFAULT_SOURCE
#endif

/* This translation unit owns the launcher media-admission boundary.  A
 * former development switch could revive an on-disk archive cache; reject it
 * even for direct, non-CMake builds so original media remains the runtime
 * owner in every Firestaff build. */
#if defined(FIRESTAFF_DEVELOPMENT_MEDIA_EXTRACTION)
#error "FIRESTAFF_DEVELOPMENT_MEDIA_EXTRACTION is retired; use native in-memory media readers"
#endif

#include "asset_status_m12.h"
#include "csb_v1_amiga_english_programs.h"
#include "asset_find_by_hash.h"
#include "dm2_v1_fmtowns_disc.h"
#include "csb_v1_fmtowns_cd.h"
#include "firestaff_fmtowns_disc.h"
#include "dm1_v1_fmtowns_startup.h"
#include "dm1_v1_native_dungeon_compat.h"
#include "dm1_amiga_flat_adf_zip.h"
#ifndef FIRESTAFF_ASSET_STATUS_TESTING
#include "dm2_v1_boot.h"
#include "dm1_v1_iigs_installation.h"
#endif
#include "firestaff_zip_extract.h"
#include "fs_portable_compat.h"
#include "nexus_v1_bpk_archive.h"
#include "nexus_v1_iso_reader.h"
#include "theron_v1_track02.h"
#include "theron_v1_native_zip.h"
#include "theron_v1_track02_raw_media_intake.h"

#include <stdint.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#ifdef _WIN32
#include <sys/stat.h>
#include <sys/utime.h>
#include <windows.h>
#else
#include <sys/stat.h>
#include <utime.h>
#include <unistd.h>
#include <dirent.h>
#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif
#endif

/* dm1_v2_modern_assets_pc34.h provides the V2.2 modern-assets pipeline
 * (manifest validation, shape-source fallback chain, missing-asset guard).
 * It is compiled into firestaff_v2 and linked via firestaff_m11 → firestaff_m12,
 * so the symbols are available at M12 link time. */
#include "dm1_v2_asset_pipeline_pc34.h"
#include "menu_startup_m12.h"

#define M12_SEARCH_ROOT_COUNT 3

typedef struct {
    uint32_t state[4];
    uint64_t bitCount;
    unsigned char buffer[64];
    size_t bufferSize;
} M12_Md5Context;

typedef struct {
    const char* gameId;
    const char* versionId;
    const char* label;
    const char* shortLabel;
    const char* const* names;
    const char* md5;
    int architecture;
} M12_VersionSpec;

typedef struct {
    const char* gameId;
    const M12_VersionSpec* versions;
    size_t versionCount;
} M12_GameVersionSpec;

typedef struct {
    const char* gameId;
    const char* roleId;
    const char* label;
    const char* md5;
    int matchAnyVersion;
} M12_RequiredFileSpec;

static const M12_AssetVersionStatus* m12_first_matched_version(
    const M12_AssetStatus* status,
    int gameIndex);
static int m12_path_is_virtual_asset(const char* path);
static void m12_copy_string(char* out, size_t outSize, const char* value);
static int m12_ascii_equals_ignore_case(const char* a, const char* b);
static int m12_ascii_contains_ignore_case(const char* text, const char* needle);
static int m12_read_file_bytes(const char* path,
                               unsigned char** outData,
                               size_t* outSize);
#if defined(FIRESTAFF_DEVELOPMENT_MEDIA_EXTRACTION)
static int m12_read_csb_fmtowns_staged_image(const char* path,
                                             uint8_t** outData,
                                             size_t* outSize);
#endif
static void m12_init_version_metadata(M12_AssetStatus* status);
static void m12_init_required_file_metadata(M12_AssetStatus* status,
                                            int gameIndex);
static int m12_version_is_launchable(const char* gameId,
                                     const M12_VersionSpec* version);

static int m12_explicit_path_is_archive(const char* path) {
    const char* extension;
    if (!path || path[0] == '\0') {
        return 0;
    }
    extension = strrchr(path, '.');
    if (!extension) return 0;
    /* A selected Atari disk image is already a precise media root.
     * Promoting ST/STX/MSA to its parent can expand the single-game launch
     * into every neighboring archive before Atari-specific admission binds
     * the requested image. Match extensions case-insensitively because
     * filenames from archives and removable-media tools vary in casing. */
    if (m12_ascii_equals_ignore_case(extension, ".st") ||
        m12_ascii_equals_ignore_case(extension, ".stx") ||
        m12_ascii_equals_ignore_case(extension, ".msa")) {
        return 1;
    }
    /* Direct container selections stay rooted at the selected package;
     * parent scanning can otherwise bind an unrelated sibling edition. */
    return m12_ascii_equals_ignore_case(extension, ".7z") ||
           m12_ascii_equals_ignore_case(extension, ".rar") ||
           m12_ascii_equals_ignore_case(extension, ".zip") ||
           m12_ascii_equals_ignore_case(extension, ".iso");
}

typedef struct {
    M12_AssetStatus* status;
    const M12_AssetStatusScanOptions* options;
} M12_ScanProgressContext;

static void m12_scan_progress_init(M12_AssetScanProgress* progress) {
    if (!progress) {
        return;
    }
    memset(progress, 0, sizeof(*progress));
    progress->active = 1;
    /* A complete inventory has three shared phases plus three phases per
     * game. The earlier explicit-file preflight is reset before this scan. */
    progress->totalSteps = 3U + (size_t)M12_ASSET_GAME_COUNT * 3U;
    snprintf(progress->currentTask, sizeof(progress->currentTask),
             "starting");
}

static int m12_scan_progress_update(M12_ScanProgressContext* ctx,
                                    const char* task,
                                    const char* gameId,
                                    const char* path,
                                    int advanceStep) {
    M12_AssetScanProgress* progress;
    if (!ctx || !ctx->status) {
        return 1;
    }
    progress = &ctx->status->scanProgress;
    if (!progress->active && !progress->complete && !progress->cancelled) {
        m12_scan_progress_init(progress);
    }
    if (advanceStep && progress->completedSteps < progress->totalSteps) {
        ++progress->completedSteps;
        progress->currentStepPercent = 0U;
    }
    snprintf(progress->currentTask, sizeof(progress->currentTask),
             "%s", task ? task : "");
    snprintf(progress->currentGameId, sizeof(progress->currentGameId),
             "%s", gameId ? gameId : "");
    snprintf(progress->currentPath, sizeof(progress->currentPath),
             "%s", path ? path : "");
    if (ctx->options && ctx->options->cancelFlag &&
        *ctx->options->cancelFlag) {
        progress->cancelRequested = 1;
    }
    if (ctx->options && ctx->options->progressFn &&
        !ctx->options->progressFn(progress, ctx->options->progressUserData)) {
        progress->cancelRequested = 1;
    }
    if (progress->cancelRequested) {
        progress->active = 0;
        progress->cancelled = 1;
        progress->complete = 0;
        return 0;
    }
    return 1;
}

static int m12_scan_progress_set_step_percent(M12_ScanProgressContext* ctx,
                                               unsigned int percent) {
    M12_AssetScanProgress* progress;
    if (!ctx || !ctx->status) return 1;
    progress = &ctx->status->scanProgress;
    if (percent > 100U) percent = 100U;
    /* A phase may inspect multiple archive candidates. Their individual
     * inflate counters restart at zero, but the launcher progress represents
     * the whole scan and must never move backwards within the same phase. */
    if (percent < progress->currentStepPercent) {
        percent = progress->currentStepPercent;
    }
    if (progress->currentStepPercent == percent) return 1;
    progress->currentStepPercent = percent;
    if (ctx->options && ctx->options->cancelFlag &&
        *ctx->options->cancelFlag) {
        progress->cancelRequested = 1;
    }
    if (ctx->options && ctx->options->progressFn &&
        !ctx->options->progressFn(progress,
                                  ctx->options->progressUserData)) {
        progress->cancelRequested = 1;
    }
    if (progress->cancelRequested) {
        progress->active = 0;
        progress->cancelled = 1;
        progress->complete = 0;
        return 0;
    }
    return 1;
}

static void m12_scan_progress_finish(M12_AssetStatus* status,
                                     int complete,
                                     int cancelled) {
    M12_AssetScanProgress* progress;
    if (!status) {
        return;
    }
    progress = &status->scanProgress;
    if (!progress->active && !progress->cancelRequested && !progress->cancelled) {
        m12_scan_progress_init(progress);
    }
    progress->active = 0;
    progress->cancelled = cancelled ? 1 : 0;
    progress->complete = complete ? 1 : 0;
    progress->currentStepPercent = 0U;
    if (complete && progress->completedSteps < progress->totalSteps) {
        progress->completedSteps = progress->totalSteps;
    }
    snprintf(progress->currentTask, sizeof(progress->currentTask),
             "%s", cancelled ? "cancelled" : "complete");
    progress->currentGameId[0] = '\0';
    progress->currentPath[0] = '\0';
}

static void m12_scan_publish_cancelled_status(M12_AssetStatus* status,
                                              const char* requestedDataDir,
                                              const char* legacyFallbackDir) {
    M12_AssetScanProgress progress;
    int language;
    int i;
    if (!status) {
        return;
    }
    progress = status->scanProgress;
    language = status->dm1DungeonLanguage;
    memset(status, 0, sizeof(*status));
    status->dm1DungeonLanguage = language;
    status->scanProgress = progress;
    FirestaffTheronMedia_Init(&status->theronMedia);
    if (requestedDataDir && requestedDataDir[0] != '\0') {
        m12_copy_string(status->dataDir, sizeof(status->dataDir), requestedDataDir);
    }
    if (legacyFallbackDir && legacyFallbackDir[0] != '\0') {
        m12_copy_string(status->legacyFallbackDir,
                        sizeof(status->legacyFallbackDir),
                        legacyFallbackDir);
    }
    m12_init_version_metadata(status);
    for (i = 0; i < M12_ASSET_GAME_COUNT; ++i) {
        m12_init_required_file_metadata(status, i);
    }
    m12_scan_progress_finish(status, 0, 1);
}

#ifdef FIRESTAFF_ASSET_STATUS_TESTING
static M12_AssetStatusScanMetrics g_m12ScanMetrics;
static char g_m12TestDm1Pc34EnglishGraphicsMd5[M12_ASSET_MD5_CAPACITY];
static char g_m12TestDm1MultiGraphicsMd5[M12_ASSET_MD5_CAPACITY];
static char g_m12TestDm1DungeonMd5[M12_ASSET_MD5_CAPACITY];
static char g_m12TestCsbGraphicsMd5[M12_ASSET_MD5_CAPACITY];
static char g_m12TestCsbPc34GraphicsMd5[M12_ASSET_MD5_CAPACITY];
static char g_m12TestCsbDungeonMd5[M12_ASSET_MD5_CAPACITY];
static char g_m12TestDm2GraphicsMd5[M12_ASSET_MD5_CAPACITY];
static char g_m12TestDm2DungeonMd5[M12_ASSET_MD5_CAPACITY];
static char g_m12TestDm2Pc98DemoGraphicsMd5[M12_ASSET_MD5_CAPACITY];
static char g_m12TestNexusDataMd5[M12_ASSET_MD5_CAPACITY];
static char g_m12TestTheronTrack02Md5[M12_ASSET_MD5_CAPACITY];

void M12_AssetStatus_TestResetScanMetrics(void) {
    memset(&g_m12ScanMetrics, 0, sizeof(g_m12ScanMetrics));
}

M12_AssetStatusScanMetrics M12_AssetStatus_TestGetScanMetrics(void) {
    return g_m12ScanMetrics;
}

void M12_AssetStatus_TestSetDm1Pc34EnglishSyntheticHashes(const char* graphicsMd5,
                                                          const char* dungeonMd5) {
    snprintf(g_m12TestDm1Pc34EnglishGraphicsMd5,
             sizeof(g_m12TestDm1Pc34EnglishGraphicsMd5),
             "%s",
             graphicsMd5 ? graphicsMd5 : "");
    snprintf(g_m12TestDm1DungeonMd5,
             sizeof(g_m12TestDm1DungeonMd5),
             "%s",
             dungeonMd5 ? dungeonMd5 : "");
}

void M12_AssetStatus_TestSetDm1MultilanguageSyntheticHashes(const char* graphicsMd5,
                                                            const char* dungeonMd5) {
    snprintf(g_m12TestDm1MultiGraphicsMd5,
             sizeof(g_m12TestDm1MultiGraphicsMd5),
             "%s",
             graphicsMd5 ? graphicsMd5 : "");
    snprintf(g_m12TestDm1DungeonMd5,
             sizeof(g_m12TestDm1DungeonMd5),
             "%s",
             dungeonMd5 ? dungeonMd5 : "");
}

void M12_AssetStatus_TestSetDm2SyntheticHashes(const char* graphicsMd5,
                                               const char* dungeonMd5) {
    snprintf(g_m12TestDm2GraphicsMd5,
             sizeof(g_m12TestDm2GraphicsMd5),
             "%s",
             graphicsMd5 ? graphicsMd5 : "");
    snprintf(g_m12TestDm2DungeonMd5,
             sizeof(g_m12TestDm2DungeonMd5),
             "%s",
             dungeonMd5 ? dungeonMd5 : "");
}

void M12_AssetStatus_TestSetDm2Pc98DemoSyntheticHash(const char* graphicsMd5) {
    snprintf(g_m12TestDm2Pc98DemoGraphicsMd5,
             sizeof(g_m12TestDm2Pc98DemoGraphicsMd5),
             "%s",
             graphicsMd5 ? graphicsMd5 : "");
}

void M12_AssetStatus_TestSetCsbSyntheticHashes(const char* graphicsMd5,
                                               const char* dungeonMd5) {
    snprintf(g_m12TestCsbGraphicsMd5,
             sizeof(g_m12TestCsbGraphicsMd5),
             "%s",
             graphicsMd5 ? graphicsMd5 : "");
    snprintf(g_m12TestCsbDungeonMd5,
             sizeof(g_m12TestCsbDungeonMd5),
             "%s",
             dungeonMd5 ? dungeonMd5 : "");
}

void M12_AssetStatus_TestSetCsbPc34SyntheticHash(const char* graphicsMd5) {
    snprintf(g_m12TestCsbPc34GraphicsMd5,
             sizeof(g_m12TestCsbPc34GraphicsMd5),
             "%s", graphicsMd5 ? graphicsMd5 : "");
}

void M12_AssetStatus_TestSetNexusSyntheticHash(const char* dataMd5) {
    snprintf(g_m12TestNexusDataMd5,
             sizeof(g_m12TestNexusDataMd5),
             "%s",
             dataMd5 ? dataMd5 : "");
}

void M12_AssetStatus_TestSetTheronSyntheticHash(const char* track02Md5) {
    snprintf(g_m12TestTheronTrack02Md5,
             sizeof(g_m12TestTheronTrack02Md5),
             "%s",
             track02Md5 ? track02Md5 : "");
}
#endif

static const char* const g_dm1IigsGraphicsNames[] = {"GRAPHICS.GAME", NULL};
static const char* const g_dm1GraphicsNames[] = {"GRAPHICS.DAT", NULL};
static const char* const g_csbGraphicsNames[] = {"GRAPHICS.DAT", "CSBGRAPH.DAT", NULL};
static const char* const g_dm2GraphicsNames[] = {"GRAPHICS.DAT", "DM2GRAPHICS.DAT", "SKULLKEEP.GFX", NULL};
static const char* const g_nexusArchiveNames[] = {
    /* Sega Saturn CD image / extracted archive markers */
    "DM.BIN",           /* primary Saturn CD image marker */
    "SEGADATA.BIN",     /* Saturn data track */
    "Dungeon-Master-Nexus_SEGA-Saturn_JA.zip",
    NULL
};
/* DMWeb documents the English and French discs as separate fan-translation
 * media lines, not as alternate Japanese retail releases.  Keep the exact
 * container identities here so an ISO containing the unchanged retail
 * DM.BIN is not reported as Japanese merely because its inner marker hashes
 * to the Japanese executable. */
static const char* const g_nexusEnglishIsoNames[] = {
    "Dungeon Master Nexus (English).iso",
    NULL
};
static const char* const g_nexusFrenchIsoNames[] = {
    "Dungeon Master Nexus (French).iso",
    NULL
};

static const M12_VersionSpec g_dm1Versions[] = {
    {"dm1", "fmtowns-en", "FM Towns English", "FM Towns EN", g_dm1GraphicsNames, "c10c512f63461ebe79b5ac365115b61b", M12_ARCH_FM_TOWNS},
    {"dm1", "fmtowns-ja", "FM Towns Japanese", "FM Towns JP", g_dm1GraphicsNames, "edf47d7da5de8184604d6d80477ef01f", M12_ARCH_FM_TOWNS},
    {"dm1", "pc34-en", "PC 3.4 English", "PC 3.4 EN", g_dm1GraphicsNames, "fa6b1aa29e191418713bf2cda93d962e", M12_ARCH_PC},
    {"dm1", "pc34-multi", "PC 3.4 Multilanguage", "PC 3.4 ML", g_dm1GraphicsNames, "f934d97e43e1ba6e5159839acbcd0611", M12_ARCH_PC},
    {"dm1", "st10a-en", "Atari ST 1.0 English (December 8)", "ST 1.0a EN", g_dm1GraphicsNames, "b3cfd84e44cdf07ce2eeba47e87f772b", M12_ARCH_ATARI_ST},
    {"dm1", "st10b-en", "Atari ST 1.0 English (December 11)", "ST 1.0b EN", g_dm1GraphicsNames, "7eee396993745e8af212f44d75ff6c1a", M12_ARCH_ATARI_ST},
    {"dm1", "st11-en", "Atari ST 1.1 English", "ST 1.1 EN", g_dm1GraphicsNames, "5095a13692702235d2e74f6b2b1367a9", M12_ARCH_ATARI_ST},
    {"dm1", "st12-en", "Atari ST 1.2 English", "ST 1.2 EN", g_dm1GraphicsNames, "9ce2eaf7a9e78620e3f17594437caffa", M12_ARCH_ATARI_ST},
    {"dm1", "st12-de", "Atari ST 1.2 German", "ST 1.2 DE", g_dm1GraphicsNames, "2bdc5f431f84c0ece738f54dbd787c3b", M12_ARCH_ATARI_ST},
    {"dm1", "st13-fr", "Atari ST 1.3 French", "ST 1.3 FR", g_dm1GraphicsNames, "0d7af44dd14f383464288abdcec76afc", M12_ARCH_ATARI_ST},
    {"dm1", "amiga20-en", "Amiga 2.0 English", "Amiga 2.0 EN", g_dm1GraphicsNames, "6a2f135b53c2220f0251fa103e2a6e7e", M12_ARCH_AMIGA},
    {"dm1", "amiga20-fr", "Amiga 2.0 French", "Amiga 2.0 FR", g_dm1GraphicsNames, "dd373954b3fb127db7387946131ea322", M12_ARCH_AMIGA},
    {"dm1", "amiga20-de", "Amiga 2.0/2.2 German", "Amiga 2.x DE", g_dm1GraphicsNames, "0679e39da9dcc2e855cb33c6c64ddcb5", M12_ARCH_AMIGA},
    {"dm1", "amiga21-en", "Amiga 2.1/2.2 English", "Amiga 2.x EN", g_dm1GraphicsNames, "b35931b55db649a1bd2d415b61b29801", M12_ARCH_AMIGA},
    {"dm1", "amiga36-multi", "Amiga 3.6 Multilanguage", "Amiga 3.6 ML", g_dm1GraphicsNames, "7f9458e4a3972d06e649a6fa85a7f34b", M12_ARCH_AMIGA},
    {"dm1", "amiga-demo-en", "Amiga Demo English", "Amiga Demo EN", g_dm1GraphicsNames, "491ca939f9abb33ceeb26619b841fe91", M12_ARCH_AMIGA},
    {"dm1", "iigs20-en", "Apple IIGS 2.0 English", "IIGS 2.0 EN", g_dm1IigsGraphicsNames, "1045a36952e64eb2bc7b4c7b2965b112", M12_ARCH_APPLE_IIGS},
    {"dm1", "iigs21-en", "Apple IIGS 2.1 English", "IIGS 2.1 EN", g_dm1IigsGraphicsNames, "1045a36952e64eb2bc7b4c7b2965b112", M12_ARCH_APPLE_IIGS}
};

static const M12_VersionSpec g_csbVersions[] = {
    /* Victor's original FM Towns CD has both CDATA (English) and CJDATA
     * (Japanese).  These MD5 values are from the files in the original
     * raw-2352 image, not filenames or repacked data.  Greatstone's FM
     * Towns extraction provides the corresponding asset inventory. */
    {"csb", "fmtowns-en", "FM Towns English", "FMT EN", g_csbGraphicsNames, "405b757038eea3c263e60f240854d6de", M12_ARCH_FM_TOWNS},
    {"csb", "fmtowns-ja", "FM Towns Japanese", "FMT JP", g_csbGraphicsNames, "761d6fc588b31aeaaa9caf3725e111b9", M12_ARCH_FM_TOWNS},
    /* ReDMCSB COMPILE.H:199-243: A31E is the original Amiga 3.1 English
     * media family.  Its GRAPHICS.DAT identity is also recorded by the
     * Amiga decoder and data validator; scanner and M11 must admit it. */
    {"csb", "amiga31-en", "Amiga 3.1 English", "Amiga 3.1 EN", g_csbGraphicsNames, "21197b1d4994fd835c403d5a33dcac2b", M12_ARCH_AMIGA},
    /* Greatstone's original EN/FR/GE ADF and ReDMCSB COMPILE.H:246-272
     * identify the A31M/A33M family: APPB.FTL is the language selector and
     * the version-specific KAOS.FTL is the game program. It shares the PC34
     * graphics payload, so TITL.DAT remains the package discriminator. */
    {"csb", "amiga31-multi", "Amiga 3.1/3.3 Multilanguage", "Amiga 3.1/3.3 ML", g_csbGraphicsNames, "61fbfd56887c94adc26888a9491c6611", M12_ARCH_AMIGA},
    {"csb", "st20-21-en", "Atari ST 2.0/2.1 English", "ST 2.1 EN", g_csbGraphicsNames, "ebf6a57af3f27782e358c0490bfd2f2e", M12_ARCH_ATARI_ST},
    {"csb", "st20-21-hd-en", "Atari ST 2.x English hard-disk", "ST 2.x HD", g_csbGraphicsNames, "e0ce7ac5160ca5540e90cf09ab9fad49", M12_ARCH_ATARI_ST},
    {"csb", "amiga35-en", "Amiga 3.5 English", "Amiga 3.5 EN", g_csbGraphicsNames, "291e1bc6803e3dc4b974c60117ca5d68", M12_ARCH_AMIGA},
    {"csb", "amiga35-multi", "Amiga 3.5 Multilanguage", "Amiga 3.5 ML", g_csbGraphicsNames, "cefaddfdf5651df2c91f61b5611a8362", M12_ARCH_AMIGA}
};

static const M12_VersionSpec g_dm2Versions[] = {
    {"dm2", "fmtowns-ja", "FM Towns Japanese", "FM Towns JP", g_dm2GraphicsNames, "027ff3b8ddc2c4c4cdda7ada0b0bc46c", M12_ARCH_FM_TOWNS},
    {"dm2", "pc-en", "PC English", "PC EN", g_dm2GraphicsNames, "25247ede4dabb6a71e5dabdfbcd5907d", M12_ARCH_PC},
    {"dm2", "pc-fr", "PC French", "PC FR", g_dm2GraphicsNames, "b4d733576ea60c41737f79f212faf528", M12_ARCH_PC},
    {"dm2", "pc-jewel", "PC German/English JewelCase", "PC JewelCase", g_dm2GraphicsNames, "e52ab5e01715042b16a4dcff02052e5d", M12_ARCH_PC},
    {"dm2", "pc98-ja-demo", "PC-9801 Japanese Demo", "PC-98 Demo", g_dm2GraphicsNames, "a0277195099b2ace51d4e085f7eef835", M12_ARCH_PC98},
    {"dm2", "amiga-en", "Amiga AGA English", "Amiga EN", g_dm2GraphicsNames, "1c940ea95703eaea0ecdf84d17e954b9", M12_ARCH_AMIGA},
    {"dm2", "mac-en-retail", "Macintosh English retail", "Mac EN retail", g_dm2GraphicsNames, "5cab25f6b975957eae4a203174e7f2a6", M12_ARCH_MAC},
};

static const M12_VersionSpec g_nexusVersions[] = {
    /* DM.BIN is byte-identical across the Japanese retail and English/French
     * fan-translation discs. It is an admission marker, not region evidence.
     * The Japanese extracted profile is populated only by the regional
     * RLOWFIX/TITLE/MENU/FONT fingerprint below. */
    {"nexus", "nexus-saturn-jp", "Nexus Sega Saturn JP (extracted)", "Saturn JP", g_nexusArchiveNames, "", M12_ARCH_SATURN},
    {"nexus", "nexus", "Nexus original Sega Saturn JP", "nexus", g_nexusArchiveNames, "96e511c8d36ccbe30a48ba36c59df194", M12_ARCH_SATURN},
    {"nexus", "nexus2", "Nexus V2 upscaled graphics", "nexus2", g_nexusArchiveNames, "", M12_ARCH_SATURN},
    {"nexus", "nexus-saturn-en-fan-v2", "Nexus Sega Saturn English fan translation v2", "Saturn EN v2", g_nexusEnglishIsoNames, "cf158b32f342c168fc570d36a0f1c637", M12_ARCH_SATURN},
    {"nexus", "nexus-saturn-fr-fan", "Nexus Sega Saturn French fan translation", "Saturn FR", g_nexusFrenchIsoNames, "2efb0e8c41f01dea3faa41328ce87f46", M12_ARCH_SATURN},
    {"nexus", "nexus-saturn-en-extracted", "Nexus Sega Saturn English (extracted resources)", "Saturn EN extracted", g_nexusArchiveNames, "", M12_ARCH_SATURN},
    {"nexus", "nexus-saturn-fr-extracted", "Nexus Sega Saturn French (extracted resources)", "Saturn FR extracted", g_nexusArchiveNames, "", M12_ARCH_SATURN},
    {"nexus", "nexus-saturn-jp-cue", "Nexus Sega Saturn Japanese CUE/BIN", "Saturn JP CUE", g_nexusArchiveNames, "", M12_ARCH_SATURN},
    {"nexus", "nexus-saturn-en-cue", "Nexus Sega Saturn English CUE/BIN", "Saturn EN CUE", g_nexusEnglishIsoNames, "", M12_ARCH_SATURN},
    {"nexus", "nexus-saturn-fr-cue", "Nexus Sega Saturn French CUE/BIN", "Saturn FR CUE", g_nexusFrenchIsoNames, "", M12_ARCH_SATURN}
};

typedef struct {
    const char* versionId;
    const char* rlowfixMd5;
    const char* titleMd5;
    const char* menuMd5;
    const char* fontMd5;
} M12_NexusExtractedRegionSpec;

/* These fingerprints are from the authenticated regional retail resources.
 * DM.BIN is intentionally absent: its hash is shared by all three regions. */
static const M12_NexusExtractedRegionSpec g_nexusExtractedRegions[] = {
    {"nexus-saturn-jp",
     "bb650a4e6f7b6374ba8aa86a61f8f523",
     "693e0f451da462072ff39dfec553c544",
     "c2776768ff25287c79013a1452253ca0",
     "427735a9997e4324815867105788bf49"},
    {"nexus-saturn-en-extracted",
     "14c3a7e6fed2dc9e53a727640d4c9348",
     "0b293be24d06eb550b27442ac9e8924c",
     "a6f2272a4f6cb3c6b3b33012bc5b15ed",
     "7bea3db1ccfe7cd8f32e364685cb0937"},
    {"nexus-saturn-fr-extracted",
     "ecbecff383d6ee8330e68e38417be9c8",
     "5c917a7db5bb0409d5d84086886c9aa6",
     "fcf8a00fbb92593ed9ae908f8e285cda",
     "fc1de196b359ae2f56a1c1fee94a6dbf"},
    {NULL, NULL, NULL, NULL, NULL}
};

/* Theron's Quest — PC Engine / TurboGrafx-16 (Hudson Soft, 1992).
 * Phase 0 gate PASSED (2026-05-27): CD-ROM Track 02 hashes confirmed from cdromance.org.
 * Data track is Track 02 from CUE/BIN or CUE/ISO disc images. The full JP
 * CUE INDEX 01 projection is tracked separately from its authentic 149-sector
 * empty suffix.
 * JP: MD5 b7afb338ad31be1025b53f9aff12d73a (Track 02 .bin)
 * US: MD5 f23601102138f87c33025877767ebf76 (Track 02 .bin)
 * MyAbandonware TG-CD English/Japanese Rev 1 downloads (page checked 2026-06-03):
 * JP CUE Track 02 ISO:  62a39bbf43415c9739c41c2481080a49
 * JP Rev 1 empty suffix: 397039af02d50d15c70b74088eb8a1cb
 * US Track 02 ISO:       ceb02343868f80cec899e9b239aff2da
 * OneDrive: 1drv.ms/f/s!AsBu7boYHQokbYK3rjKY0b5_ra8 (DMFiles/Games folder)
 * Subdir candidates: theron/jp/, theron/us/, theron/ */
static const char* const g_theronTrack02Names[] = {
    "track02.bin",
    "track02.iso",
    "Theron's Quest (Japan) (Track 02).bin",
    "Dungeon Master - Theron's Quest (Japan) (Track 02).bin",
    "Theron's Quest (US) (Track 02).bin",
    "Dungeon Master - Theron's Quest (USA) (Track 02).bin",
    "Theron's Quest (Japan) (Track 02).iso",
    "Theron's Quest (US) (Track 02).iso",
    "TQJP02.bin",
    "TQJP02.iso",
    "TQJP02-Track02.iso",
    "TQJP02End.iso",
    "TQUS02.bin",
    "TQUS02.iso",
    "TQUS02End.iso",
    "THQUEST.BIN",
    NULL
};

static const M12_VersionSpec g_theronVersions[] = {
    {"theron", "pce-en", "TurboGrafx-16 US (Track 02)", "TG16 US",
     g_theronTrack02Names, "f23601102138f87c33025877767ebf76", M12_ARCH_PCE},
    {"theron", "pce-en-clonecd", "TurboGrafx-16 US (CloneCD Track 02)", "TG16 US CloneCD",
     g_theronTrack02Names, "168bd6a63784e91885df8c47be62ab5a", M12_ARCH_PCE},
    {"theron", "pce-jp", "PC Engine JP (Track 02)", "PCE JP",
     g_theronTrack02Names, "b7afb338ad31be1025b53f9aff12d73a", M12_ARCH_PCE},
    {"theron", "pce-en-iso", "TurboGrafx-16 US (Track 02 ISO)", "TG16 US ISO",
     g_theronTrack02Names, "ceb02343868f80cec899e9b239aff2da", M12_ARCH_PCE},
    {"theron", "pce-jp-cue-iso", "PC Engine JP Rev 1 (Track 02 CUE ISO)", "PCE JP Rev1 ISO",
     g_theronTrack02Names, THERON_TRACK02_MD5_JP_ISO, M12_ARCH_PCE},
    {"theron", "pce-jp-rev1-iso", "PC Engine JP Rev 1 (Track 02 ISO)", "PCE JP Rev1",
     g_theronTrack02Names, THERON_TRACK02_MD5_JP_REV1_ISO, M12_ARCH_PCE}
};

static const M12_GameVersionSpec g_games[] = {
    {"dm1", g_dm1Versions, sizeof(g_dm1Versions) / sizeof(g_dm1Versions[0])},
    {"csb", g_csbVersions, sizeof(g_csbVersions) / sizeof(g_csbVersions[0])},
    {"dm2", g_dm2Versions, sizeof(g_dm2Versions) / sizeof(g_dm2Versions[0])},
    {"nexus", g_nexusVersions, sizeof(g_nexusVersions) / sizeof(g_nexusVersions[0])},
    {"theron", g_theronVersions, sizeof(g_theronVersions) / sizeof(g_theronVersions[0])}
};

static const M12_RequiredFileSpec g_requiredFiles[] = {
    {"dm1", "graphics", "GRAPHICS.DAT", NULL, 1},
    /* ReDMCSB LOADSAVE.C F0435_STARTEND_LoadGame opens the selected
     * platform's DUNGEON.DAT. The Amiga v2.0 German GRAPHICS.DAT identity
     * 0679e39da9dcc2e855cb33c6c64ddcb5 pairs with the original ADF dungeon
     * hash 59e332cf47852d5c7c88a9538f0adcea. */
    {"dm1", "dungeon", "DUNGEON.DAT", "766450c940651fc021c92fe5d0d0b3a6;050fb2cfded1b502ec2c53956b94c5bd;e0333c81c52e957dacd3b45739d077c9;30028fb6a301ecb20127ef0b3af32b05;3dc0a932d0e0adfe59878f07c51700c5;dfd82fb7d44e4b5cc81add257655c966;fe098f70ce83cfe3f2333565093daf35;cea11d6e9f7e1698fc95329fe3fb0899;ebccb5f99c4437adcb34d9228b57eb6a;c4a54af4284f40bc3d53fe2c7ef5195b;c0e1bf1b9c5578681879d624bb28e663;59e332cf47852d5c7c88a9538f0adcea;78848e1a2d3d5a11e5954deb8c7b772b", 0},
    {"csb", "graphics", "GRAPHICS.DAT", NULL, 1},
    /* The three hashes are PC/Atari/Amiga, FM Towns CDATA and FM Towns
     * CJDATA respectively.  A required-file MD5 can be a semicolon-separated
     * alternative set; exactly one verified member satisfies this role. */
    {"csb", "dungeon", "DUNGEON.DAT", "6695d2acebce49f95db1d8f3a5c733de;83c56cf1b779e7460a55c9299ebeb04b;7ca51c17ef8bd542ca5f0273672ec1a5", 0},
    {"dm2", "graphics", "GRAPHICS.DAT", NULL, 1},
    {"dm2", "dungeon", "DUNGEON.DAT", "6caccd7875009e82fe2e28e7f6d6adc0", 0},
    {"nexus", "data", "DM.BIN / Saturn data marker", NULL, 1},
    /* Theron Track 02 is an alternative-version role: any catalogued
     * JP/US BIN/ISO Track 02 hash in g_theronVersions[] satisfies the
     * launch gate and is surfaced through this single required-file row. */
    {"theron", "track02", "Track 02 data image (JP/US BIN/ISO)", "b7afb338ad31be1025b53f9aff12d73a", 1},
    {NULL, NULL, NULL, NULL, 0}
};

static const char* const g_assetCandidateSubdirs[] = {
    "dm1", "", "csb", "dm2", "nexus",
    "dm1-multilingual",
    "theron-extras/japan", "theron-extras/usa",
    "theron", "theron/jp", "theron/us", NULL
};

static const char* const g_originalCandidateNames[] = {
    "GRAPHICS.DAT",
    "DUNGEON.DAT",
    "TITLE",
    "TITLE.DAT",
    "SWOOSH",
    "SWOOSH.DAT",
    "DUNGEONF.DAT",
    "DUNGEONG.DAT",
    "DUNGEONB.DAT",
    "HCSB.HTC",
    "HCSBF.HTC",
    "HCSBG.HTC",
    "HCSB.DAT",
    "HINT.FTL",
    "ANIMATE.DAT",
    "ANIMATE.SCR",
    "ANIMATE.FTL",
    "CHAOS.FTL",
    "FTLCODE",
    "SWITCH.DAT",
    "MINI.DAT",
    "MINIF.DAT",
    "MINIG.DAT",
    "CSBGAME.DAT",
    "CSBGRAPH.DAT",
    "CSB.DAT",
    "DM2GRAPHICS.DAT",
    "DM2DUNGEON.DAT",
    "SKULLKEEP.GFX",
    "DUNGEON_MOD.DAT",
    "DUNGEON_BETA.dat",
    "DUNGEON_TEST.DAT",
    "DUNGEON_XMAP.dat",
    "DUNGEON_SHOP.DAT",
    "DUNGEON_1MONS.dat",
    /* Theron's original Track 02 distributions are commonly surfaced as
     * these ISO/BIN filenames. They are evidence candidates even when the
     * bytes are later rejected by the version MD5 gate. */
    "TQJP02End.iso",
    "TQUS02End.iso",
    "TQJP02.bin",
    "TQUS02.bin",
    "00.hmp.mid",
    "01.hmp.mid",
    "02.hmp.mid",
    "03.hmp.mid",
    "04.hmp.mid",
    "05.hmp.mid",
    "06.hmp.mid",
    "07.hmp.mid",
    "08.hmp.mid",
    "09.hmp.mid",
    "0a.hmp.mid",
    "0b.hmp.mid",
    "0c.hmp.mid",
    "0d.hmp.mid",
    "0e.hmp.mid",
    "0f.hmp.mid",
    "10.hmp.mid",
    "11.hmp.mid",
    "12.hmp.mid",
    "13.hmp.mid",
    "14.hmp.mid",
    "15.hmp.mid",
    "16.hmp.mid",
    "17.hmp.mid",
    "18.hmp.mid",
    "19.hmp.mid",
    "1a.hmp.mid",
    "1b.hmp.mid",
    "1c.hmp.mid",
    "DM.BIN",                  /* Nexus Sega Saturn primary CD image */
    "SEGADATA.BIN",       /* Nexus Sega Saturn data track */
    "Dungeon-Master-Nexus_SEGA-Saturn_JA.zip",
    "MENU.BPK",
    "track02.bin",
    "track02.iso",
    "Theron's Quest (Japan) (Track 02).bin",
    "Dungeon Master - Theron's Quest (Japan) (Track 02).bin",
    "Theron's Quest (US) (Track 02).bin",
    "Dungeon Master - Theron's Quest (USA) (Track 02).bin",
    "Theron's Quest (Japan) (Track 02).iso",
    "Theron's Quest (US) (Track 02).iso",
    "TQJP02.bin",
    "TQJP02.iso",
    "TQJP02End.iso",
    "TQUS02.bin",
    "TQUS02.iso",
    "TQUS02End.iso",
    "THQUEST.BIN",
    NULL
};

static int m12_dm2_virtual_path_has_native_owner(
    const M12_AssetVersionStatus* version);

static int m12_game_index_from_id(const char* gameId) {
    size_t i;
    if (!gameId) {
        return -1;
    }
    for (i = 0U; i < sizeof(g_games) / sizeof(g_games[0]); ++i) {
        if (strcmp(g_games[i].gameId, gameId) == 0) {
            return (int)i;
        }
    }
    return -1;
}

static const M12_GameVersionSpec* m12_find_game_spec(const char* gameId) {
    int index = m12_game_index_from_id(gameId);
    return index >= 0 ? &g_games[index] : NULL;
}

static void m12_md5_init(M12_Md5Context* ctx) {
    if (!ctx) {
        return;
    }
    ctx->state[0] = 0x67452301U;
    ctx->state[1] = 0xefcdab89U;
    ctx->state[2] = 0x98badcfeU;
    ctx->state[3] = 0x10325476U;
    ctx->bitCount = 0U;
    ctx->bufferSize = 0U;
}

static uint32_t m12_md5_rotate_left(uint32_t value, uint32_t shift) {
    return (value << shift) | (value >> (32U - shift));
}

static uint32_t m12_md5_f(uint32_t x, uint32_t y, uint32_t z) {
    return (x & y) | (~x & z);
}

static uint32_t m12_md5_g(uint32_t x, uint32_t y, uint32_t z) {
    return (x & z) | (y & ~z);
}

static uint32_t m12_md5_h(uint32_t x, uint32_t y, uint32_t z) {
    return x ^ y ^ z;
}

static uint32_t m12_md5_i(uint32_t x, uint32_t y, uint32_t z) {
    return y ^ (x | ~z);
}

static void m12_md5_transform(uint32_t state[4], const unsigned char block[64]) {
    static const uint32_t s[] = {
        7U, 12U, 17U, 22U, 7U, 12U, 17U, 22U, 7U, 12U, 17U, 22U, 7U, 12U, 17U, 22U,
        5U, 9U, 14U, 20U, 5U, 9U, 14U, 20U, 5U, 9U, 14U, 20U, 5U, 9U, 14U, 20U,
        4U, 11U, 16U, 23U, 4U, 11U, 16U, 23U, 4U, 11U, 16U, 23U, 4U, 11U, 16U, 23U,
        6U, 10U, 15U, 21U, 6U, 10U, 15U, 21U, 6U, 10U, 15U, 21U, 6U, 10U, 15U, 21U
    };
    static const uint32_t k[] = {
        0xd76aa478U, 0xe8c7b756U, 0x242070dbU, 0xc1bdceeeU,
        0xf57c0fafU, 0x4787c62aU, 0xa8304613U, 0xfd469501U,
        0x698098d8U, 0x8b44f7afU, 0xffff5bb1U, 0x895cd7beU,
        0x6b901122U, 0xfd987193U, 0xa679438eU, 0x49b40821U,
        0xf61e2562U, 0xc040b340U, 0x265e5a51U, 0xe9b6c7aaU,
        0xd62f105dU, 0x02441453U, 0xd8a1e681U, 0xe7d3fbc8U,
        0x21e1cde6U, 0xc33707d6U, 0xf4d50d87U, 0x455a14edU,
        0xa9e3e905U, 0xfcefa3f8U, 0x676f02d9U, 0x8d2a4c8aU,
        0xfffa3942U, 0x8771f681U, 0x6d9d6122U, 0xfde5380cU,
        0xa4beea44U, 0x4bdecfa9U, 0xf6bb4b60U, 0xbebfbc70U,
        0x289b7ec6U, 0xeaa127faU, 0xd4ef3085U, 0x04881d05U,
        0xd9d4d039U, 0xe6db99e5U, 0x1fa27cf8U, 0xc4ac5665U,
        0xf4292244U, 0x432aff97U, 0xab9423a7U, 0xfc93a039U,
        0x655b59c3U, 0x8f0ccc92U, 0xffeff47dU, 0x85845dd1U,
        0x6fa87e4fU, 0xfe2ce6e0U, 0xa3014314U, 0x4e0811a1U,
        0xf7537e82U, 0xbd3af235U, 0x2ad7d2bbU, 0xeb86d391U
    };
    uint32_t a = state[0];
    uint32_t b = state[1];
    uint32_t c = state[2];
    uint32_t d = state[3];
    uint32_t x[16];
    size_t i;

    for (i = 0; i < 16U; ++i) {
        size_t j = i * 4U;
        x[i] = (uint32_t)block[j] |
               ((uint32_t)block[j + 1U] << 8U) |
               ((uint32_t)block[j + 2U] << 16U) |
               ((uint32_t)block[j + 3U] << 24U);
    }

    for (i = 0; i < 64U; ++i) {
        uint32_t f;
        uint32_t g;
        uint32_t temp = d;
        if (i < 16U) {
            f = m12_md5_f(b, c, d);
            g = (uint32_t)i;
        } else if (i < 32U) {
            f = m12_md5_g(b, c, d);
            g = (5U * (uint32_t)i + 1U) % 16U;
        } else if (i < 48U) {
            f = m12_md5_h(b, c, d);
            g = (3U * (uint32_t)i + 5U) % 16U;
        } else {
            f = m12_md5_i(b, c, d);
            g = (7U * (uint32_t)i) % 16U;
        }
        d = c;
        c = b;
        b = b + m12_md5_rotate_left(a + f + k[i] + x[g], s[i]);
        a = temp;
    }

    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
}

static void m12_md5_update(M12_Md5Context* ctx, const unsigned char* data, size_t size) {
    size_t i;
    if (!ctx || (!data && size != 0U)) {
        return;
    }
    ctx->bitCount += (uint64_t)size * 8U;
    for (i = 0; i < size; ++i) {
        ctx->buffer[ctx->bufferSize++] = data[i];
        if (ctx->bufferSize == sizeof(ctx->buffer)) {
            m12_md5_transform(ctx->state, ctx->buffer);
            ctx->bufferSize = 0U;
        }
    }
}

static void m12_md5_final(M12_Md5Context* ctx, char outHex[33]) {
    static const unsigned char padding[64] = {0x80U};
    unsigned char length[8];
    unsigned char digest[16];
    size_t i;
    if (!ctx || !outHex) {
        return;
    }
    for (i = 0; i < 8U; ++i) {
        length[i] = (unsigned char)((ctx->bitCount >> (8U * i)) & 0xffU);
    }
    m12_md5_update(ctx,
                   padding,
                   (ctx->bufferSize < 56U) ? (56U - ctx->bufferSize) : (120U - ctx->bufferSize));
    m12_md5_update(ctx, length, sizeof(length));
    for (i = 0; i < 4U; ++i) {
        digest[i * 4U] = (unsigned char)(ctx->state[i] & 0xffU);
        digest[i * 4U + 1U] = (unsigned char)((ctx->state[i] >> 8U) & 0xffU);
        digest[i * 4U + 2U] = (unsigned char)((ctx->state[i] >> 16U) & 0xffU);
        digest[i * 4U + 3U] = (unsigned char)((ctx->state[i] >> 24U) & 0xffU);
    }
    for (i = 0; i < 16U; ++i) {
        static const char hex[] = "0123456789abcdef";
        outHex[i * 2U] = hex[(digest[i] >> 4U) & 0x0fU];
        outHex[i * 2U + 1U] = hex[digest[i] & 0x0fU];
    }
    outHex[32] = '\0';
}

int m12_file_md5_hex(const char* path, char outHex[33]) {
    unsigned char buffer[4096];
    size_t bytesRead;
    FILE* fp;
    M12_Md5Context ctx;
    if (!path || path[0] == '\0' || !outHex) {
        return 0;
    }
    if (m12_path_is_virtual_asset(path)) {
        uint8_t* bytes = NULL;
        size_t byteCount = 0U;
        if (!asset_read_path_alloc(path, &bytes, &byteCount) || !bytes ||
            byteCount == 0U) {
            free(bytes);
            return 0;
        }
        m12_md5_init(&ctx);
        m12_md5_update(&ctx, bytes, byteCount);
        m12_md5_final(&ctx, outHex);
        free(bytes);
        return 1;
    }
    fp = fopen(path, "rb");
    if (!fp) {
        return 0;
    }
    m12_md5_init(&ctx);
    while ((bytesRead = fread(buffer, 1U, sizeof(buffer), fp)) > 0U) {
        m12_md5_update(&ctx, buffer, bytesRead);
    }
    if (ferror(fp)) {
        fclose(fp);
        return 0;
    }
    fclose(fp);
    m12_md5_final(&ctx, outHex);
    return 1;
}

/* Pass 446: filename-only asset identity claims are forbidden — every
 * required asset (DUNGEON.DAT, GRAPHICS.DAT, Track 02 .bin, etc.) must
 * be verified against its spec-supplied MD5 (DEFS.H, G1134, and the
 * Firestaff graphics-hash registry).  ReDMCSB CEDTINCA.C
 * F7059_ReadDungeonPartWithChecksum applies the same idea to the
 * dungeon read path.  This helper exposes the canonical
 *   m12_file_md5_hex(path, md5Hex);
 *   strcmp(md5Hex, spec->md5) == 0
 * gate so other call sites can compose it; asset_status_m12's primary
 * scan path uses an MD5-keyed lookup (asset_find_by_md5) that
 * delegates the same identity check, but this helper is the
 * contract-protected reference form. */
int m12_file_md5_matches_spec(const char* path, const char* specMd5) {
    char md5Hex[33];
    if (!path || !specMd5 || specMd5[0] == '\0') {
        return 0;
    }
    if (!m12_file_md5_hex(path, md5Hex)) {
        return 0;
    }
    return strcmp(md5Hex, specMd5) == 0;
}

int m12_bytes_md5_hex(const uint8_t* bytes,
                      size_t byteCount,
                      char outHex[33]) {
    M12_Md5Context ctx;
    if (!outHex) {
        return 0;
    }
    outHex[0] = '\0';
    if (!bytes || byteCount == 0U) {
        return 0;
    }
    m12_md5_init(&ctx);
    m12_md5_update(&ctx, bytes, byteCount);
    m12_md5_final(&ctx, outHex);
    return outHex[0] != '\0';
}

/* Hash a source-owned member without materializing it.  Nested ADF/STX
 * receipts are decoded by asset_read_virtual_path_alloc(), while ordinary
 * files retain the streaming file reader above. */
static int m12_path_md5_hex(const char* path, char outHex[33]) {
    uint8_t* bytes = NULL;
    size_t byteCount = 0U;
    if (!path || !outHex) return 0;
    if (!m12_path_is_virtual_asset(path)) return m12_file_md5_hex(path, outHex);
    if (asset_scan_cache_lookup_virtual_md5(path, outHex)) return 1;
    if (!asset_read_virtual_path_alloc(path, &bytes, &byteCount) ||
        byteCount == 0U) {
        free(bytes);
        return 0;
    }
    m12_bytes_md5_hex(bytes, byteCount, outHex);
    free(bytes);
    return outHex[0] != '\0';
}

/* The HME-242 FM Towns release is distributed as a ZIP containing a raw
 * MODE1/2352 image.  Its GRAPHICS.DAT and DUNGEON.DAT are not ZIP members,
 * so the generic archive walker cannot see their hashes.  Probe only the
 * original image in memory, then leave the archive untouched for the DM2
 * boot owner to reopen.  This is discovery, never extraction to disk. */
static int m12_admit_dm2_fmtowns_archive(M12_AssetStatus* status,
                                         int gameIndex,
                                         const char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
                                         size_t rootCount,
                                         const char* preferredArchive) {
    static const char archiveName[] =
        "Dungeon-Master-II-Skullkeep_FM-Towns_JA.zip";
    size_t rootIndex;
    size_t versionIndex;

    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT ||
        strcmp(g_games[gameIndex].gameId, "dm2") != 0) {
        return 0;
    }
    for (versionIndex = 0U; versionIndex < g_games[gameIndex].versionCount;
         ++versionIndex) {
        M12_AssetVersionStatus* version = &status->versions[gameIndex][versionIndex];
        if (strcmp(g_games[gameIndex].versions[versionIndex].versionId,
                   "fmtowns-ja") == 0 && version->matched &&
            strstr(version->matchedPath, "::") != NULL) {
            /* A previous generic hash match may name loose DATA/GRAPHICS.DAT
             * bytes that came from an extracted HME-242 disc.  That proves
             * the GDAT identity but does not preserve the CUE/IMG owner that
             * supplies AUTOEXEC, the native animation streams and CDDA.
             * Keep a virtual match only when the DM2 boot scanner confirms
             * that its outer source has a native runtime owner. Otherwise
             * let the edition-specific archive readers select a bootable
             * sibling (for example, the PC DOS ZIP) instead of allowing an
             * unsupported image member to shadow it in catalogue order. */
            if (m12_dm2_virtual_path_has_native_owner(version)) return 1;
            version->matched = 0;
            version->matchedPath[0] = '\0';
            version->matchedMd5[0] = '\0';
        }
    }
    for (rootIndex = 0U; rootIndex < rootCount; ++rootIndex) {
        char candidate[3][M12_ASSET_DATA_DIR_CAPACITY];
        size_t candidateCount = 0U;
        size_t candidateIndex;
        if (preferredArchive && preferredArchive[0] != '\0' &&
            strstr(preferredArchive, archiveName) != NULL) {
            m12_copy_string(candidate[candidateCount++], sizeof(candidate[0]),
                            preferredArchive);
        }
        snprintf(candidate[candidateCount++], sizeof(candidate[0]), "%s/%s",
                 roots[rootIndex], archiveName);
        snprintf(candidate[candidateCount++], sizeof(candidate[0]), "%s/dm2/%s",
                 roots[rootIndex], archiveName);
        for (candidateIndex = 0U; candidateIndex < candidateCount; ++candidateIndex) {
            uint8_t* image = NULL;
            size_t imageSize = 0U;
            uint8_t* cue = NULL;
            size_t cueSize = 0U;
            uint8_t* graphics = NULL;
            size_t graphicsSize = 0U;
            uint8_t* dungeon = NULL;
            size_t dungeonSize = 0U;
            char imageMember[512];
            char graphicsMd5[33];
            char dungeonMd5[33];
            DM2_V1_FmtownsDiscReceipt receipt;
            int accepted = 0;

            if (firestaff_zip_extract_by_suffix(candidate[candidateIndex], ".cue",
                                                &cue, &cueSize) != 0 ||
                !fmtowns_cue_parse_image_member((const char*)cue, cueSize,
                                                imageMember, sizeof(imageMember)) ||
                firestaff_zip_extract_by_name(candidate[candidateIndex], imageMember,
                                               &image, &imageSize) != 0 ||
                dm2_v1_fmtowns_disc_probe(image, imageSize, &receipt) != 0 ||
                dm2_v1_fmtowns_disc_extract_alloc(image, imageSize,
                                                   &receipt.graphics_dat,
                                                   &graphics, &graphicsSize) != 0 ||
                dm2_v1_fmtowns_disc_extract_alloc(image, imageSize,
                                                   &receipt.dungeon_dat,
                                                   &dungeon, &dungeonSize) != 0) {
                free(image);
                free(cue);
                free(graphics);
                free(dungeon);
                continue;
            }
            free(cue);
            m12_bytes_md5_hex(graphics, graphicsSize, graphicsMd5);
            m12_bytes_md5_hex(dungeon, dungeonSize, dungeonMd5);
            accepted = strcmp(graphicsMd5,
                              "027ff3b8ddc2c4c4cdda7ada0b0bc46c") == 0 &&
                       strcmp(dungeonMd5,
                              "74c7549f174574201988bf936385841a") == 0;
            free(image);
            free(graphics);
            free(dungeon);
            if (!accepted) {
                continue;
            }
            for (versionIndex = 0U;
                 versionIndex < g_games[gameIndex].versionCount;
                 ++versionIndex) {
                M12_AssetVersionStatus* version =
                    &status->versions[gameIndex][versionIndex];
                if (strcmp(version->versionId, "fmtowns-ja") != 0) {
                    continue;
                }
                version->matched = 1;
                if (preferredArchive &&
                    strcmp(candidate[candidateIndex], preferredArchive) == 0) {
                    size_t clearIndex;
                    /* A selected retail archive is an explicit platform
                     * choice.  Do not retain a sibling PC match merely
                     * because the catalogue lists PC first. */
                    for (clearIndex = 0U;
                         clearIndex < g_games[gameIndex].versionCount;
                         ++clearIndex) {
                        if (clearIndex != versionIndex) {
                            memset(&status->versions[gameIndex][clearIndex], 0,
                                   sizeof(status->versions[gameIndex][clearIndex]));
                            status->versions[gameIndex][clearIndex].gameId =
                                g_games[gameIndex].versions[clearIndex].gameId;
                            status->versions[gameIndex][clearIndex].versionId =
                                g_games[gameIndex].versions[clearIndex].versionId;
                            status->versions[gameIndex][clearIndex].label =
                                g_games[gameIndex].versions[clearIndex].label;
                            status->versions[gameIndex][clearIndex].shortLabel =
                                g_games[gameIndex].versions[clearIndex].shortLabel;
                        }
                    }
                }
                snprintf(version->matchedPath, sizeof(version->matchedPath),
                         "%s::DATA/GRAPHICS.DAT", candidate[candidateIndex]);
                snprintf(version->matchedMd5, sizeof(version->matchedMd5),
                         "%s", graphicsMd5);
                /* The boot owner reads the raw CD image from this archive in
                 * RAM.  A direct archive must remain the exact handoff, not
                 * its parent directory where another port may be present. */
                m12_copy_string(status->runtimeDataDirs[gameIndex],
                                sizeof(status->runtimeDataDirs[gameIndex]),
                                candidate[candidateIndex]);
                return 1;
            }
        }
    }
    return 0;
}

/* The DM1 FM Towns release is a raw MODE1/2048 BIN inside a ZIP.  The
 * language payloads are ISO members, not ZIP members, so filename/hash
 * discovery alone cannot admit them.  Verify both the real GRAPHICS.DAT and
 * DUNGEON.DAT before exposing either language to the launcher. */
static int m12_admit_dm1_fmtowns_archive(
    M12_AssetStatus* status, int gameIndex,
    const char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
    size_t rootCount, const char* preferredArchive) {
    static const char archiveName[] = "Dungeon-Master_FM-Towns_JA-EN.zip";
    static const char* const graphicsMd5[] = {
        "c10c512f63461ebe79b5ac365115b61b",
        "edf47d7da5de8184604d6d80477ef01f"
    };
    static const char* const dungeonMd5[] = {
        "3dc0a932d0e0adfe59878f07c51700c5",
        "fe098f70ce83cfe3f2333565093daf35"
    };
    /* Keep renamed ZIP discovery working for both the published container
     * and the user's ZIP repack of its original BIN/CUE media. Admission
     * below still requires the exact language-specific GRAPHICS.DAT and
     * DUNGEON.DAT hashes, so the outer archive identity only narrows search. */
    static const char* const archiveMd5[] = {
        "1fa2aaf81c1ed47ae6cf58d0bfda87f0",
        "1510d033f2e22686bf4b4e78e91390a5"
    };
    size_t rootIndex;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT ||
        strcmp(g_games[gameIndex].gameId, "dm1") != 0) return 0;
    for (rootIndex = 0U; rootIndex < rootCount; ++rootIndex) {
        char (*candidate)[ASSET_PATH_MAX] = calloc(
            2U + 256U * (sizeof(archiveMd5) / sizeof(archiveMd5[0])),
            sizeof(*candidate));
        size_t candidateCount = 0U;
        size_t candidateIndex;
        int exactFile = preferredArchive && FSP_FileExists(preferredArchive) &&
            !FSP_DirExists(preferredArchive);
        if (!candidate) return 0;
        if (exactFile) {
            /* An explicit source remains terminal even when it is renamed. */
            m12_copy_string(candidate[candidateCount++], sizeof(candidate[0]),
                            preferredArchive);
        } else {
            size_t archiveHashIndex;
            snprintf(candidate[candidateCount++], sizeof(candidate[0]), "%s/%s",
                     roots[rootIndex], archiveName);
            snprintf(candidate[candidateCount++], sizeof(candidate[0]), "%s/dm1/%s",
                     roots[rootIndex], archiveName);
            /* Exact original container fingerprint locates renamed copies
             * without opening unrelated archives. The ordinary-file collector
             * reuses the scan's physical hash cache; inner CUE/BIN and both
             * language graphics/world hashes below still decide admission. */
            for (archiveHashIndex = 0U;
                 archiveHashIndex < sizeof(archiveMd5) / sizeof(archiveMd5[0]);
                 ++archiveHashIndex) {
                int hashMatches = asset_collect_files_by_md5(
                    roots[rootIndex], archiveMd5[archiveHashIndex],
                    candidate + candidateCount, 256U, 32);
                if (hashMatches < 0) {
                    fprintf(stderr, "firestaff: media-discovery-incomplete game=dm1 platform=fm-towns path=%s reason=%s\n",
                        roots[rootIndex], hashMatches == -2 ? "candidate-limit" : "allocation-or-path");
                    free(candidate);
                    return 0;
                }
                candidateCount += (size_t)hashMatches;
            }
        }
        for (candidateIndex = 0U; candidateIndex < candidateCount;
             ++candidateIndex) {
            uint8_t* image = NULL;
            size_t imageSize = 0U;
            uint8_t* cue = NULL;
            size_t cueSize = 0U;
            char imageMember[M12_ASSET_DATA_DIR_CAPACITY];
            FmtownsDiscProbeResult disc;
            int language;
            int accepted = 0;
            int anyAccepted = 0;
            size_t previous;
            for (previous = 0U; previous < candidateIndex; ++previous)
                if (strcmp(candidate[previous], candidate[candidateIndex]) == 0) break;
            if (previous != candidateIndex) continue;
            if (firestaff_zip_extract_by_suffix(candidate[candidateIndex], ".cue",
                                                &cue, &cueSize) != 0 ||
                !fmtowns_cue_parse_image_member((const char *)cue, cueSize,
                                                imageMember, sizeof(imageMember)) ||
                firestaff_zip_extract_by_name(candidate[candidateIndex],
                                               imageMember, &image,
                                               &imageSize) != 0 ||
                fmtowns_disc_probe(image, imageSize, FMTOWNS_SECTOR_2048,
                                   &disc) != 0) {
                free(cue);
                free(image);
                continue;
            }
            free(cue);
            for (language = 0; language < 2; ++language) {
                const char* directory = language == 0 ? "DATA" : "JDATA";
                const FmtownsIsoEntry* graphics =
                    fmtowns_disc_find(&disc, language == 0
                                      ? "DATA/GRAPHICS.DAT"
                                      : "JDATA/GRAPHICS.DAT");
                const FmtownsIsoEntry* dungeon =
                    fmtowns_disc_find(&disc, language == 0
                                      ? "DATA/DUNGEON.DAT"
                                      : "JDATA/DUNGEON.DAT");
                uint8_t* graphicsBytes = NULL;
                uint8_t* dungeonBytes = NULL;
                size_t graphicsSize = 0U, dungeonSize = 0U;
                char graphicsHash[33], dungeonHash[33];
                (void)directory;
                if (!graphics || !dungeon ||
                    fmtowns_disc_extract_alloc(image, imageSize,
                                               FMTOWNS_SECTOR_2048, graphics,
                                               &graphicsBytes, &graphicsSize) != 0 ||
                    fmtowns_disc_extract_alloc(image, imageSize,
                                               FMTOWNS_SECTOR_2048, dungeon,
                                               &dungeonBytes, &dungeonSize) != 0) {
                    free(graphicsBytes);
                    free(dungeonBytes);
                    continue;
                }
                m12_bytes_md5_hex(graphicsBytes, graphicsSize, graphicsHash);
                m12_bytes_md5_hex(dungeonBytes, dungeonSize, dungeonHash);
                accepted = strcmp(graphicsHash, graphicsMd5[language]) == 0 &&
                           strcmp(dungeonHash, dungeonMd5[language]) == 0;
                free(graphicsBytes);
                free(dungeonBytes);
                if (!accepted) continue;
                accepted = 1;
                anyAccepted = 1;
                {
                    const char* versionId = language == 0 ? "fmtowns-en" : "fmtowns-ja";
                    size_t versionIndex;
                    for (versionIndex = 0U;
                         versionIndex < g_games[gameIndex].versionCount;
                         ++versionIndex) {
                        M12_AssetVersionStatus* version =
                            &status->versions[gameIndex][versionIndex];
                        if (strcmp(version->versionId, versionId) != 0) continue;
                        version->matched = 1;
                        snprintf(version->matchedPath, sizeof(version->matchedPath),
                                 "%s::%s/GRAPHICS.DAT", candidate[candidateIndex],
                                 language == 0 ? "DATA" : "JDATA");
                        snprintf(version->matchedMd5, sizeof(version->matchedMd5),
                                 "%s", graphicsHash);
                        break;
                    }
                }
            }
            free(image);
            if (anyAccepted) { free(candidate); return 1; }
        }
        free(candidate);
        if (exactFile) return 0;
    }
    return 0;
}

/* Retail-preservation Amiga packages: nested or direct ZIP -> ADF.
 * Member names only locate the original medium; GRAPHICS.DAT and DUNGEON.DAT
 * hashes remain the admission criteria. */
static const char* m12_dm1_loose_dungeon_md5(const char* graphicsMd5);
static int m12_dm1_dungeon_compatible(const char* graphicsMd5,
                                            const char* dungeonMd5);
static int m12_dm1_scan_language(const M12_AssetStatusScanOptions* options) {
    return options && options->dm1DungeonLanguage >= 1 && options->dm1DungeonLanguage <= 2
        ? options->dm1DungeonLanguage : 0;
}

/* FILENAME.C F0745:84-104 applies only to I34M/A36M world names. */
static const char* m12_dm1_world_name(const char* graphicsMd5, int language) {
    if (!graphicsMd5) return "DUNGEON.DAT";
    if (strcmp(graphicsMd5, "491ca939f9abb33ceeb26619b841fe91") == 0) return "DemoDun.dat";
    if (strcmp(graphicsMd5, "f934d97e43e1ba6e5159839acbcd0611") == 0 ||
        strcmp(graphicsMd5, "7f9458e4a3972d06e649a6fa85a7f34b") == 0)
        return dm1_v1_multilang_dungeon_name(language == 1 ? "FR" : language == 2 ? "DE" : "EN");
    return "DUNGEON.DAT";
}

static const char* m12_dm1_world_hashes(const char* graphicsMd5, int language) {
    if (!graphicsMd5) return NULL;
    const char* code = language == 1 ? "FR" : language == 2 ? "DE" : "EN";
    if (language == 1 || language == 2) {
        if (strcmp(graphicsMd5, "f934d97e43e1ba6e5159839acbcd0611") == 0)
            return dm1_v1_pc34_multilang_dungeon_md5(code);
        if (strcmp(graphicsMd5, "7f9458e4a3972d06e649a6fa85a7f34b") == 0)
            return dm1_v1_amiga36_multilang_dungeon_md5(code);
    }
    return m12_dm1_loose_dungeon_md5(graphicsMd5);
}

static int m12_dm1_default_dungeon_identity(const char* graphics,
    const char* graphicsMd5, char dungeon[ASSET_PATH_MAX], char actualMd5[33], int language);
static int m12_dm1_amiga36_package_ready(const char* graphics, int language);
static int m12_dm1_complete_default_owner(const char* graphics,
                                        const char* graphicsMd5,
                                        char dungeon[ASSET_PATH_MAX], int language);

static int m12_dm1_towns_graphics_language(const char* md5) {
    if (md5 && strcmp(md5, "c10c512f63461ebe79b5ac365115b61b") == 0) return 0;
    if (md5 && strcmp(md5, "edf47d7da5de8184604d6d80477ef01f") == 0) return 1;
    return -1;
}

/* A DM1 OFS or ProDOS disk is a complete selected source. Other games retain their
 * existing multi-disk/package search policy; this is not a shared disk-format claim. */
static int m12_dm1_explicit_disk(const char* selected) {
    return selected && !strstr(selected, "::") &&
        (m12_ascii_equals_ignore_case(strrchr(selected, '.'), ".adf") ||
         m12_ascii_equals_ignore_case(strrchr(selected, '.'), ".po")) &&
        FSP_FileExists(selected) && !FSP_DirExists(selected);
}

static int m12_dm1_requested_archive_owner(const char* selected) {
    return selected && FSP_FileExists(selected) && !FSP_DirExists(selected) &&
        (m12_explicit_path_is_archive(selected) || m12_dm1_explicit_disk(selected));
}

/* Explicit original loose graphics remain the terminal owner even when a
 * canonical original archive is also present in the same scan directory. */
static int m12_dm1_requested_loose_owner(const char* selected) {
    char md5[33];
    return selected && FSP_FileExists(selected) &&
        !FSP_DirExists(selected) && !strstr(selected, "::") &&
        !m12_explicit_path_is_archive(selected) &&
        asset_file_md5_hex(selected, md5) &&
        (m12_dm1_loose_dungeon_md5(md5) || m12_dm1_towns_graphics_language(md5) >= 0);
}

static int m12_dm1_explicit_flat_adf_graphics_path(
    const char* archivePath, char* outPath, size_t outPathSize) {
    enum { M12_DM1_FLAT_ADF_MAX_ARCHIVE_BYTES = 16 * 1024 * 1024 };
    struct stat st;
    uint8_t* archive = NULL;
    size_t archiveSize = 0U;
    size_t adfSize = 0U;
    char adfName[512];
    const char* extension;
    int written;
    if (!archivePath || !outPath || outPathSize == 0U) return 0;
    outPath[0] = '\0';
    extension = strrchr(archivePath, '.');
    if (!extension || !m12_ascii_equals_ignore_case(extension, ".zip") ||
        stat(archivePath, &st) != 0 || st.st_size <= 0 ||
        (uint64_t)st.st_size > M12_DM1_FLAT_ADF_MAX_ARCHIVE_BYTES ||
        !m12_read_file_bytes(archivePath, &archive, &archiveSize)) {
        free(archive);
        return 0;
    }
    if (!dm1_amiga_flat_adf_zip_find_single_member(
            archive, archiveSize, adfName, sizeof(adfName), &adfSize) ||
        adfSize == 0U) {
        free(archive);
        return 0;
    }
    free(archive);
    written = snprintf(outPath, outPathSize, "%s::%s::GRAPHICS.DAT",
                       archivePath, adfName);
    return written >= 0 && (size_t)written < outPathSize;
}

static int m12_admit_dm1_amiga_archive_packages(
    M12_AssetStatus* status, int gameIndex,
    const char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
    size_t rootCount, const char* preferredArchive) {
    typedef struct {
        const char* outerName;
        const char* innerName;
        const char* adfName;
        const char* graphicsName;
        const char* dungeonName;
    } M12_Dm1AmigaNestedPackage;
    static const M12_Dm1AmigaNestedPackage packages[] = {
        {"Dungeon-Master_Amiga_EN_Version-20.zip",
         "Dungeon Master v2.0 (1988)(FTL).zip",
         "Dungeon Master v2.0 (1988)(FTL).adf",
         "GRAPHICS.DAT", "DUNGEON.DAT"},
        /* The supplied HD preservation route is independently packaged but
         * carries an original AmigaDOS ADF.  Admission remains based solely
         * on GRAPHICS.DAT's retail hash, not on this filename. */
        {"Dungeon-Master_Amiga_EN.zip",
         "Dungeon Master (1988)(FTL)[HD].zip",
         "Dungeon Master (1988)(FTL)[HD].adf",
         "GRAPHICS.DAT", "DUNGEON.DAT"},
        /* The multilingual 3.6 preservation ZIP contains its original ADF
         * directly, rather than wrapping it in a second ZIP. */
        {"Dungeon-Master_Amiga_36.zip", "",
         "Dungeon Master Amiga 3.6.adf", "GRAPHICS.DAT", "DUNGEON.DAT"},
        /* ScummVM distributes the original English Amiga demo as a flat ZIP.
         * Its authentic dungeon member is named DemoDun.dat rather than the
         * retail DUNGEON.DAT; both media members are authenticated below. */
        {"dm-amiga-demo-en.zip", "", "", "graphics.dat", "DemoDun.dat"}
    };
    size_t rootIndex;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT ||
        strcmp(g_games[gameIndex].gameId, "dm1") != 0) return 0;
    if (m12_dm1_requested_loose_owner(preferredArchive)) return 0;
    /* Native recovery must not re-admit a neighboring preservation set
     * after the explicit archive's edition rows have been scoped. */
    if (m12_dm1_requested_archive_owner(preferredArchive)) rootCount = 0U;
    for (rootIndex = 0U; rootIndex < rootCount ||
                              (rootIndex == 0U && preferredArchive &&
                               preferredArchive[0] != '\0');
         ++rootIndex) {
        char candidates[1U + (sizeof(packages) / sizeof(packages[0])) * 2U]
                       [M12_ASSET_DATA_DIR_CAPACITY];
        size_t candidateCount = 0U, candidateIndex;
        if (rootIndex == 0U && preferredArchive && preferredArchive[0] != '\0' &&
            FSP_FileExists(preferredArchive)) {
            m12_copy_string(candidates[candidateCount++], sizeof(candidates[0]),
                            preferredArchive);
        }
        if (rootIndex < rootCount) {
            for (size_t packageIndex = 0U;
                 packageIndex < sizeof(packages) / sizeof(packages[0]);
                 ++packageIndex) {
                snprintf(candidates[candidateCount++], sizeof(candidates[0]),
                         "%s/%s", roots[rootIndex], packages[packageIndex].outerName);
                snprintf(candidates[candidateCount++], sizeof(candidates[0]),
                         "%s/dm1/%s", roots[rootIndex], packages[packageIndex].outerName);
            }
        }
        for (candidateIndex = 0U; candidateIndex < candidateCount; ++candidateIndex) {
            char virtualGraphics[M12_ASSET_DATA_DIR_CAPACITY * 2U];
            char virtualDungeon[M12_ASSET_DATA_DIR_CAPACITY * 2U];
            char md5[M12_ASSET_MD5_CAPACITY];
            char dungeonMd5[M12_ASSET_MD5_CAPACITY];
            uint8_t *graphics = NULL;
            uint8_t *dungeon = NULL;
            size_t graphicsSize = 0U;
            size_t dungeonSize = 0U;
            size_t versionIndex;
                    int packageMatched = 0;
            for (size_t packageIndex = 0U;
                 packageIndex < sizeof(packages) / sizeof(packages[0]);
                 ++packageIndex) {
                if (strstr(candidates[candidateIndex],
                           packages[packageIndex].outerName) == NULL ||
                    (packages[packageIndex].innerName[0]
                         ? snprintf(virtualGraphics, sizeof(virtualGraphics),
                                    "%s::%s::%s::%s",
                                    candidates[candidateIndex],
                                    packages[packageIndex].innerName,
                                    packages[packageIndex].adfName,
                                    packages[packageIndex].graphicsName)
                         : packages[packageIndex].adfName[0]
                               ? snprintf(virtualGraphics, sizeof(virtualGraphics),
                                          "%s::%s::%s",
                                          candidates[candidateIndex],
                                          packages[packageIndex].adfName,
                                          packages[packageIndex].graphicsName)
                               : snprintf(virtualGraphics, sizeof(virtualGraphics),
                                          "%s::%s",
                                          candidates[candidateIndex],
                                          packages[packageIndex].graphicsName)) >=
                        (int)sizeof(virtualGraphics) ||
                    !asset_read_virtual_path_alloc(virtualGraphics, &graphics,
                                                   &graphicsSize) ||
                    graphicsSize == 0U) {
                    free(graphics);
                    graphics = NULL;
                    graphicsSize = 0U;
                    continue;
                }
                packageMatched = 1;
                break;
            }
            /* An explicitly selected flat ZIP is allowed to supply one ADF
             * by its disk contents, independent of TOSEC/crack wrapper names.
             * Require one unambiguous ADF member, then run the same exact
             * GRAPHICS/DUNGEON/version/title tuple gates as canonical media. */
            if (!packageMatched && rootIndex == 0U && preferredArchive &&
                strcmp(candidates[candidateIndex], preferredArchive) == 0 &&
                m12_dm1_explicit_flat_adf_graphics_path(
                    preferredArchive, virtualGraphics, sizeof(virtualGraphics))) {
                if (asset_read_virtual_path_alloc(virtualGraphics, &graphics,
                                                  &graphicsSize) &&
                    graphicsSize > 0U) {
                    packageMatched = 1;
                } else {
                    free(graphics);
                    graphics = NULL;
                    graphicsSize = 0U;
                }
            }
            if (!packageMatched) continue;
            m12_bytes_md5_hex(graphics, graphicsSize, md5);
            free(graphics);
            if (!csb_v1_amiga_selected_companion(virtualGraphics,
                    m12_dm1_world_name(md5, status->dm1DungeonLanguage),
                    virtualDungeon, sizeof(virtualDungeon))) continue;
            if (!asset_read_virtual_path_alloc(virtualDungeon, &dungeon,
                                               &dungeonSize) ||
                dungeonSize == 0U) {
                free(dungeon);
                continue;
            }
            m12_bytes_md5_hex(dungeon, dungeonSize, dungeonMd5);
            free(dungeon);
            if (strstr(g_requiredFiles[1].md5, dungeonMd5) == NULL ||
                !m12_dm1_dungeon_compatible(md5, dungeonMd5))
                continue;
            for (versionIndex = 0U; versionIndex < g_games[gameIndex].versionCount;
                 ++versionIndex) {
                M12_AssetVersionStatus* version =
                    &status->versions[gameIndex][versionIndex];
                if (g_games[gameIndex].versions[versionIndex].architecture ==
                        M12_ARCH_AMIGA &&
                    strcmp(md5, g_games[gameIndex].versions[versionIndex].md5) == 0) {
                    char checkedDungeon[ASSET_PATH_MAX];
                    /* TITLE.C F0437 startup companions must be ready before
                     * replacing an already complete directory-discovered owner. */
                    if (!m12_dm1_complete_default_owner(virtualGraphics, md5,
                                                        checkedDungeon, status->dm1DungeonLanguage)) continue;
                    size_t requiredIndex;
                    version->matched = 1;
                    m12_copy_string(version->matchedPath,
                                    sizeof(version->matchedPath), virtualGraphics);
                    m12_copy_string(version->matchedMd5,
                                    sizeof(version->matchedMd5), md5);
                    /* This is a bounded native ZIP -> ADF reader.
                     * The generic hash scan cannot enumerate a ZIP passed as
                     * its own root, so publish the already hash-verified
                     * GRAPHICS.DAT receipt directly for the launch gate. */
                    for (requiredIndex = 0U;
                         requiredIndex < status->requiredFileCounts[gameIndex];
                         ++requiredIndex) {
                        M12_AssetRequiredFileStatus* required =
                            &status->requiredFiles[gameIndex][requiredIndex];
                        if (required->roleId &&
                            strcmp(required->roleId, "graphics") == 0) {
                            required->matched = 1;
                            m12_copy_string(required->matchedPath,
                                            sizeof(required->matchedPath),
                                            virtualGraphics);
                            m12_copy_string(required->sourcePath,
                                            sizeof(required->sourcePath),
                                            virtualGraphics);
                            m12_copy_string(required->matchedHash,
                                            sizeof(required->matchedHash), md5);
                            break;
                        }
                    }
                    for (requiredIndex = 0U;
                         requiredIndex < status->requiredFileCounts[gameIndex];
                         ++requiredIndex) {
                        M12_AssetRequiredFileStatus* required =
                            &status->requiredFiles[gameIndex][requiredIndex];
                        if (!required->roleId ||
                            strcmp(required->roleId, "dungeon") != 0) continue;
                        required->matched = 1;
                        m12_copy_string(required->matchedPath,
                                        sizeof(required->matchedPath),
                                        virtualDungeon);
                        m12_copy_string(required->sourcePath,
                                        sizeof(required->sourcePath),
                                        virtualDungeon);
                        m12_copy_string(required->matchedHash,
                                        sizeof(required->matchedHash), dungeonMd5);
                        break;
                    }
                    /* The explicit ZIP -> ZIP -> ADF route runs after the
                     * generic directory scan has computed availability.
                     * Both required original members are now hash-verified
                     * from this same in-memory medium, so publish its gate. */
                    status->dm1Available = 1;
                    status->originalFileCandidateFound = 1;
                    return 1;
                }
            }
        }
    }
    return 0;
}

/** Admit only authenticated Atari ST media from the supplied preservation
 * archives. The [!] nested ZIP and v1.2 STX routes are read in memory, and
 * their file digests must match a known release before the launcher sees them.
 */
static int m12_admit_dm1_atari_st_nested_archive(
    M12_AssetStatus* status, int gameIndex,
    const char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
    size_t rootCount, const char* preferredArchive) {
    static const char outerName[] = "Dungeon-Master_Atari-ST_EN.zip";
    static const char directStxOuterName[] =
        "Dungeon-Master_Atari-ST_EN_Version-12.zip";
    static const char sevenZipName[] =
        "Game,Dungeon_Master,Atari_ST,Software.7z";
    static const char innerName[] = "Dungeon Master (1987)(FTL)[!].zip";
    static const char stxName[] = "Dungeon Master (1987)(FTL)[!].stx";
    static const char directStxName[] =
        "Floppy Disks STX/Dungeon Master for Atati ST v1.2 (English).stx";
    static const char sevenZipStxName[] =
        "Floppy Disks STX/Dungeon Master for Atati ST v1.1 (English).stx";
    size_t rootIndex;
    int admitted = 0;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT ||
        strcmp(g_games[gameIndex].gameId, "dm1") != 0) return 0;
    if (m12_dm1_requested_loose_owner(preferredArchive)) return 0;
    /* Native recovery must not re-admit a neighboring preservation set
     * after the explicit archive's edition rows have been scoped. */
    if (m12_dm1_requested_archive_owner(preferredArchive)) rootCount = 0U;
    for (rootIndex = 0U; rootIndex < rootCount ||
                              (rootIndex == 0U && preferredArchive &&
                               preferredArchive[0] != '\0');
         ++rootIndex) {
        char candidates[7][M12_ASSET_DATA_DIR_CAPACITY];
        size_t candidateCount = 0U, candidateIndex;
        if (rootIndex == 0U && preferredArchive && preferredArchive[0] != '\0') {
            m12_copy_string(candidates[candidateCount++], sizeof(candidates[0]),
                            preferredArchive);
        }
        /* A directly selected preservation archive has no directory search
         * root. Its candidate above is still authoritative and must be
         * examined; roots only contribute additional discovery candidates. */
        if (rootIndex < rootCount) {
            snprintf(candidates[candidateCount++], sizeof(candidates[0]), "%s/%s",
                     roots[rootIndex], outerName);
            snprintf(candidates[candidateCount++], sizeof(candidates[0]), "%s/dm1/%s",
                     roots[rootIndex], outerName);
            snprintf(candidates[candidateCount++], sizeof(candidates[0]), "%s/%s",
                     roots[rootIndex], directStxOuterName);
            snprintf(candidates[candidateCount++], sizeof(candidates[0]), "%s/dm1/%s",
                     roots[rootIndex], directStxOuterName);
            snprintf(candidates[candidateCount++], sizeof(candidates[0]), "%s/%s",
                     roots[rootIndex], sevenZipName);
            snprintf(candidates[candidateCount++], sizeof(candidates[0]), "%s/dm1/%s",
                     roots[rootIndex], sevenZipName);
        }
        for (candidateIndex = 0U; candidateIndex < candidateCount;
             ++candidateIndex) {
            char virtualGraphics[M12_ASSET_DATA_DIR_CAPACITY * 2U];
            char virtualDungeon[M12_ASSET_DATA_DIR_CAPACITY * 2U];
            char md5[M12_ASSET_MD5_CAPACITY];
            char dungeonMd5[M12_ASSET_MD5_CAPACITY];
            uint8_t* graphics = NULL;
            uint8_t* dungeon = NULL;
            size_t graphicsSize = 0U, dungeonSize = 0U, versionIndex;
            const char* candidateLeaf = strrchr(candidates[candidateIndex], '/');
            const char* candidateExtension =
                strrchr(candidates[candidateIndex], '.');
            int directStxArchive =
                strcmp(candidateLeaf ? candidateLeaf + 1 :
                       candidates[candidateIndex], directStxOuterName) == 0;
            int pathLength;
            const char* stxMember =
                directStxArchive ? directStxName :
                m12_ascii_equals_ignore_case(
                    candidateExtension, ".7z")
                    ? sevenZipStxName : stxName;
            if (!FSP_FileExists(candidates[candidateIndex])) continue;
            if (m12_ascii_equals_ignore_case(candidateExtension, ".7z")) {
                pathLength = snprintf(virtualGraphics, sizeof(virtualGraphics),
                                      "%s::%s::GRAPHICS.DAT",
                                      candidates[candidateIndex], stxMember);
            } else if (directStxArchive) {
                pathLength = snprintf(virtualGraphics, sizeof(virtualGraphics),
                                      "%s::%s::%s::GRAPHICS.DAT",
                                      candidates[candidateIndex], innerName,
                                      stxMember);
            } else {
                pathLength = snprintf(virtualGraphics, sizeof(virtualGraphics),
                                      "%s::%s::%s::GRAPHICS.DAT",
                                      candidates[candidateIndex], innerName,
                                      stxMember);
            }
            if (pathLength < 0 ||
                pathLength >= (int)sizeof(virtualGraphics) ||
                !asset_read_virtual_path_alloc(virtualGraphics, &graphics,
                                               &graphicsSize) ||
                graphicsSize == 0U) {
                free(graphics);
                continue;
            }
            m12_bytes_md5_hex(graphics, graphicsSize, md5);
            free(graphics);
            m12_copy_string(virtualDungeon, sizeof(virtualDungeon),
                            virtualGraphics);
            {
                char* leaf = NULL;
                char* cursor = virtualDungeon;
                while ((cursor = strstr(cursor, "GRAPHICS.DAT")) != NULL) {
                    leaf = cursor;
                    cursor += strlen("GRAPHICS.DAT");
                }
                if (!leaf) continue;
                memcpy(leaf, "DUNGEON.DAT", sizeof("DUNGEON.DAT"));
            }
            if (!asset_read_virtual_path_alloc(virtualDungeon, &dungeon,
                                               &dungeonSize) ||
                dungeonSize == 0U) {
                free(dungeon);
                continue;
            }
            m12_bytes_md5_hex(dungeon, dungeonSize, dungeonMd5);
            free(dungeon);
            if (strstr(g_requiredFiles[1].md5, dungeonMd5) == NULL ||
                !m12_dm1_dungeon_compatible(md5, dungeonMd5))
                continue;
            for (versionIndex = 0U;
                 versionIndex < g_games[gameIndex].versionCount;
                 ++versionIndex) {
                M12_AssetVersionStatus* version =
                    &status->versions[gameIndex][versionIndex];
                if (g_games[gameIndex].versions[versionIndex].architecture !=
                        M12_ARCH_ATARI_ST ||
                    strcmp(md5, g_games[gameIndex].versions[versionIndex].md5) !=
                        0) {
                    continue;
                }
                version->matched = 1;
                m12_copy_string(version->matchedPath,
                                sizeof(version->matchedPath), virtualGraphics);
                m12_copy_string(version->matchedMd5,
                                sizeof(version->matchedMd5), md5);
                /* Both original members were verified in the bounded nested
                 * STX reader. Publish those same receipts instead of asking
                 * a direct opaque ZIP launch to scan a sibling data root. */
                {
                    size_t requiredIndex;
                    for (requiredIndex = 0U;
                         requiredIndex < status->requiredFileCounts[gameIndex];
                         ++requiredIndex) {
                        M12_AssetRequiredFileStatus* required =
                            &status->requiredFiles[gameIndex][requiredIndex];
                        if (required->roleId &&
                            strcmp(required->roleId, "graphics") == 0) {
                            required->matched = 1;
                            m12_copy_string(required->matchedPath,
                                            sizeof(required->matchedPath),
                                            virtualGraphics);
                            m12_copy_string(required->sourcePath,
                                            sizeof(required->sourcePath),
                                            virtualGraphics);
                            m12_copy_string(required->matchedHash,
                                            sizeof(required->matchedHash), md5);
                        } else if (required->roleId &&
                                   strcmp(required->roleId, "dungeon") == 0) {
                        required->matched = 1;
                        m12_copy_string(required->matchedPath,
                                        sizeof(required->matchedPath),
                                        virtualDungeon);
                        m12_copy_string(required->sourcePath,
                                        sizeof(required->sourcePath),
                                        virtualDungeon);
                        m12_copy_string(required->matchedHash,
                                        sizeof(required->matchedHash), dungeonMd5);
                    }
                }
                }
                status->dm1Available = 1;
                status->originalFileCandidateFound = 1;
                admitted = 1;
            }
        }
    }
    return admitted;
}

/* LOADSAVE.C F0435:2336-2375 keeps a default world in its selected
 * installation. The archive reader preserves the final member directory. */
static int m12_dm1_default_dungeon_owner(const char* graphics, const char* graphicsMd5,
                                         char dungeon[ASSET_PATH_MAX], char dungeonMd5[33], int language) {
    const char* allowed = m12_dm1_world_hashes(graphicsMd5, language);
    const char* match;
    if (!allowed || !graphics) return 0;
    if (!m12_dm1_complete_default_owner(graphics, graphicsMd5, dungeon, language)) return 0;
    if (!asset_file_md5_hex(dungeon, dungeonMd5) ||
        !m12_dm1_dungeon_compatible(graphicsMd5, dungeonMd5)) return 0;
    match = strstr(allowed, dungeonMd5);
    return match && (match == allowed || match[-1] == ';') &&
        (match[32] == '\0' || match[32] == ';');
}

/* Required-file reports follow the surviving first owner after native
 * admission. Never let a broad dungeon-hash search describe another edition
 * beside Towns graphics (LOADSAVE.C F0435:2363-2367 selects DATA/JDATA). */
static void m12_publish_dm1_required_owner(M12_AssetStatus* status, int gameIndex,
                                            int finalValidation) {
    const M12_AssetVersionStatus* version;
    int selectedVersionIndex;
    const char* separator;
    const char* dungeonHash;
    char dungeon[M12_ASSET_DATA_DIR_CAPACITY];
    char nativeDungeonMd5[33];
    const char* nativeDungeonHashes;
    size_t i;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT ||
        strcmp(g_games[gameIndex].gameId, "dm1") != 0) return;
    selectedVersionIndex = M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
        status, "dm1", M12_ARCH_AUTO);
    version = selectedVersionIndex >= 0
        ? M12_AssetStatus_GetVersion(status, "dm1",
                                     (size_t)selectedVersionIndex)
        : NULL;
    if (!version || !version->versionId) return;
    for (i = 0U; i < status->requiredFileCounts[gameIndex]; ++i) {
        M12_AssetRequiredFileStatus* required = &status->requiredFiles[gameIndex][i];
        if (strcmp(required->roleId, "graphics") != 0) continue;
        required->matched = 1;
        m12_copy_string(required->matchedPath, sizeof(required->matchedPath), version->matchedPath);
        m12_copy_string(required->sourcePath, sizeof(required->sourcePath), version->matchedPath);
        m12_copy_string(required->matchedHash, sizeof(required->matchedHash), version->matchedMd5);
    }
    nativeDungeonHashes = m12_dm1_loose_dungeon_md5(version->matchedMd5);
    if (!nativeDungeonHashes && strcmp(version->versionId, "pc34-en") != 0 &&
        strcmp(version->versionId, "pc34-multi") != 0 &&
        strcmp(version->versionId, "fmtowns-en") != 0 &&
        strcmp(version->versionId, "fmtowns-ja") != 0) return;
    /* Bind native PC receipts to their original graphics hashes and
     * edition labels. */
    if ((strcmp(version->versionId, "pc34-en") == 0 &&
         strcmp(version->matchedMd5, "fa6b1aa29e191418713bf2cda93d962e") != 0) ||
        (strcmp(version->versionId, "pc34-multi") == 0 &&
         strcmp(version->matchedMd5, "f934d97e43e1ba6e5159839acbcd0611") != 0)) return;
    for (i = 0U; nativeDungeonHashes && i < status->requiredFileCounts[gameIndex]; ++i) {
        M12_AssetRequiredFileStatus* required = &status->requiredFiles[gameIndex][i];
        if (required->roleId && strcmp(required->roleId, "dungeon") == 0 &&
            status->dm1DungeonLanguage != 0 &&
            (strcmp(version->matchedMd5, "f934d97e43e1ba6e5159839acbcd0611") == 0 ||
             strcmp(version->matchedMd5, "7f9458e4a3972d06e649a6fa85a7f34b") == 0))
            required->label = m12_dm1_world_name(version->matchedMd5, status->dm1DungeonLanguage);
    }
    if (finalValidation) {
        /* A failed final companion read must not leave an earlier owner's
         * matched dungeon receipt behind when media changes during a scan. */
        for (i = 0U; i < status->requiredFileCounts[gameIndex]; ++i) {
            M12_AssetRequiredFileStatus* required = &status->requiredFiles[gameIndex][i];
            if (strcmp(required->roleId, "dungeon") != 0) continue;
            required->matched = 0;
            required->matchedPath[0] = required->sourcePath[0] = required->matchedHash[0] = '\0';
        }
    }
    separator = strstr(version->matchedPath, "::");
    if (nativeDungeonHashes) {
        if (!m12_dm1_default_dungeon_owner(version->matchedPath,
                version->matchedMd5, dungeon, nativeDungeonMd5, status->dm1DungeonLanguage)) return;
        dungeonHash = nativeDungeonMd5;
    } else {
        dungeonHash = strcmp(version->versionId, "fmtowns-en") == 0
            ? "3dc0a932d0e0adfe59878f07c51700c5"
            : "fe098f70ce83cfe3f2333565093daf35";
        if (separator) {
            if (snprintf(dungeon, sizeof(dungeon), "%.*s::%s/DUNGEON.DAT",
                    (int)(separator - version->matchedPath), version->matchedPath,
                    strcmp(version->versionId, "fmtowns-en") == 0 ? "DATA" : "JDATA") >=
                    (int)sizeof(dungeon)) return;
        } else {
            char parent[M12_ASSET_DATA_DIR_CAPACITY];
            if (!FSP_ParentDir(parent, sizeof(parent), version->matchedPath) ||
                FSP_FindUniqueFileIgnoreCase(parent, "DUNGEON.DAT", dungeon, sizeof(dungeon)) != 1 ||
                !asset_file_matches_md5(dungeon, dungeonHash)) return;
        }
    }
    for (i = 0U; i < status->requiredFileCounts[gameIndex]; ++i) {
        M12_AssetRequiredFileStatus* required = &status->requiredFiles[gameIndex][i];
        if (strcmp(required->roleId, "dungeon") != 0) continue;
        required->matched = 1;
        m12_copy_string(required->matchedPath, sizeof(required->matchedPath), dungeon);
        m12_copy_string(required->sourcePath, sizeof(required->sourcePath), dungeon);
        m12_copy_string(required->matchedHash, sizeof(required->matchedHash), dungeonHash);
    }
}

#ifndef FIRESTAFF_ASSET_STATUS_TESTING
/* Packed ownership is proved by a supported original pair in the exact
 * selected archive. A filename is only a locator, never an edition identity. */
static int m12_dm2_profile_has_exact_zip_owner(
    const DM2_V1_BootProfile* profile, const char* archive) {
    size_t n = strlen(archive);
    return profile->assets_verified &&
        (profile->platform == DM2_PLATFORM_PC_EN ||
         profile->platform == DM2_PLATFORM_PC_FR ||
         profile->platform == DM2_PLATFORM_PC_JEWEL ||
         profile->platform == DM2_PLATFORM_FMTOWNS_JA ||
         profile->platform == DM2_PLATFORM_MAC_EN ||
         profile->platform == DM2_PLATFORM_AMIGA_EN) &&
        dm2_v1_boot_asset_hash_pair_supported(profile->graphics_md5,
                                               profile->dungeon_md5) &&
        strncmp(profile->graphics_path, archive, n) == 0 &&
        strncmp(profile->graphics_path + n, "::", 2u) == 0 &&
        strncmp(profile->dungeon_path, archive, n) == 0 &&
        strncmp(profile->dungeon_path + n, "::", 2u) == 0;
}

/* The HME-242 Towns CUE owns DATA/GRAPHICS.DAT and DATA/DUNGEON.DAT. The
 * archive-member MD5 cache already binds positive receipts to the source ZIP's
 * current file identity and change timestamps. Reuse that receipt only for
 * directory discovery, after an earlier full DM2 boot-profile scan proved
 * the complete retail pair. An explicitly selected archive always goes
 * through the boot scanner again. */
static int m12_admit_cached_dm2_fmtowns_zip_profile(
    M12_AssetStatus* status, int gameIndex, const char* archive) {
    static const char graphics_md5[] =
        "027ff3b8ddc2c4c4cdda7ada0b0bc46c";
    static const char dungeon_md5[] =
        "74c7549f174574201988bf936385841a";
    char graphics_path[M12_ASSET_DATA_DIR_CAPACITY];
    char dungeon_path[M12_ASSET_DATA_DIR_CAPACITY];
    char cached_graphics_md5[33];
    char cached_dungeon_md5[33];
    size_t i;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT ||
        !archive || !archive[0] ||
        snprintf(graphics_path, sizeof(graphics_path),
                 "%s::DATA/GRAPHICS.DAT", archive) >=
            (int)sizeof(graphics_path) ||
        snprintf(dungeon_path, sizeof(dungeon_path),
                 "%s::DATA/DUNGEON.DAT", archive) >=
            (int)sizeof(dungeon_path) ||
        !asset_scan_cache_lookup_virtual_md5(graphics_path,
                                              cached_graphics_md5) ||
        !asset_scan_cache_lookup_virtual_md5(dungeon_path,
                                              cached_dungeon_md5) ||
        strcmp(cached_graphics_md5, graphics_md5) != 0 ||
        strcmp(cached_dungeon_md5, dungeon_md5) != 0 ||
        !dm2_v1_boot_asset_hash_pair_supported(cached_graphics_md5,
                                               cached_dungeon_md5)) {
        return 0;
    }
    for (i = 0U; i < g_games[gameIndex].versionCount; ++i) {
        M12_AssetVersionStatus* version = &status->versions[gameIndex][i];
        if (strcmp(version->versionId, "fmtowns-ja") != 0) continue;
        version->matched = 1;
        m12_copy_string(version->matchedPath, sizeof(version->matchedPath),
                        graphics_path);
        m12_copy_string(version->matchedMd5, sizeof(version->matchedMd5),
                        cached_graphics_md5);
        return 1;
    }
    return 0;
}

static void m12_cache_dm2_fmtowns_zip_profile(
    const DM2_V1_BootProfile* profile, const char* archive) {
    char graphics_path[M12_ASSET_DATA_DIR_CAPACITY];
    char dungeon_path[M12_ASSET_DATA_DIR_CAPACITY];
    if (!profile || !archive || !archive[0] ||
        strcmp(profile->version_id, "fmtowns-ja") != 0 ||
        strcmp(profile->graphics_md5,
               "027ff3b8ddc2c4c4cdda7ada0b0bc46c") != 0 ||
        strcmp(profile->dungeon_md5,
               "74c7549f174574201988bf936385841a") != 0 ||
        snprintf(graphics_path, sizeof(graphics_path),
                 "%s::DATA/GRAPHICS.DAT", archive) >=
            (int)sizeof(graphics_path) ||
        snprintf(dungeon_path, sizeof(dungeon_path),
                 "%s::DATA/DUNGEON.DAT", archive) >=
            (int)sizeof(dungeon_path) ||
        strcmp(profile->graphics_path, graphics_path) != 0 ||
        strcmp(profile->dungeon_path, dungeon_path) != 0) {
        return;
    }
    (void)asset_scan_cache_store_virtual_md5(graphics_path,
                                              profile->graphics_md5);
    (void)asset_scan_cache_store_virtual_md5(dungeon_path,
                                              profile->dungeon_md5);
}

typedef struct {
    M12_ScanProgressContext* scan;
    const char* archive;
    int started;
} M12_Dm2ArchiveProgressContext;

static int m12_dm2_archive_extract_progress(uint64_t completedBytes,
                                            uint64_t totalBytes,
                                            void* userData) {
    M12_Dm2ArchiveProgressContext* context =
        (M12_Dm2ArchiveProgressContext*)userData;
    unsigned int percent;
    if (!context || !context->scan || totalBytes == 0u) return 0;
    if (!context->started) {
        if (!m12_scan_progress_update(context->scan,
                "reading original DM2 disc image", "dm2",
                context->archive, 0)) return 0;
        context->started = 1;
    }
    percent = completedBytes >= totalBytes
        ? 100U
        : (unsigned int)(completedBytes * 100U / totalBytes);
    return m12_scan_progress_set_step_percent(context->scan, percent);
}

/* Directory inventory registers DOS candidates without erasing other ports.
 * An explicit ZIP selection instead owns the entire result, including failure. */
static int m12_admit_dm2_zip_profile(M12_AssetStatus* status, int gameIndex,
                                      const char* archive, int exclusive,
                                      M12_ScanProgressContext* progress) {
    size_t i;
    int admitted = 0;
    int scanResult;
    int cachedFmtownsProfile = 0;
    DM2_V1_BootProfile profile;
    M12_Dm2ArchiveProgressContext archiveProgress;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT ||
        strcmp(g_games[gameIndex].gameId, "dm2") != 0 || !archive ||
        !FSP_FileExists(archive) ||
        !m12_ascii_equals_ignore_case(strrchr(archive, '.'), ".zip")) return 0;
    if (exclusive) {
        for (i = 0u; i < g_games[gameIndex].versionCount; ++i) {
            status->versions[gameIndex][i].matched = 0;
            status->versions[gameIndex][i].matchedPath[0] = '\0';
            status->versions[gameIndex][i].matchedMd5[0] = '\0';
        }
        status->runtimeDataDirs[gameIndex][0] = '\0';
    } else {
        cachedFmtownsProfile = m12_admit_cached_dm2_fmtowns_zip_profile(
            status, gameIndex, archive);
    }
    if (cachedFmtownsProfile) return 1;
    dm2_v1_boot_profile_init(&profile);
    memset(&archiveProgress, 0, sizeof(archiveProgress));
    archiveProgress.scan = progress;
    archiveProgress.archive = archive;
    scanResult = dm2_v1_boot_scan_assets_with_progress(
        &profile, archive,
        progress ? m12_dm2_archive_extract_progress : NULL,
        progress ? &archiveProgress : NULL);
    if (scanResult == -2) {
        dm2_v1_boot_cleanup(&profile);
        return -1;
    }
    if (scanResult == 0 &&
        m12_dm2_profile_has_exact_zip_owner(&profile, archive)) {
        for (i = 0u; i < g_games[gameIndex].versionCount; ++i) {
            M12_AssetVersionStatus* version = &status->versions[gameIndex][i];
            if (strcmp(version->versionId, profile.version_id) != 0) continue;
            version->matched = 1;
            m12_copy_string(version->matchedPath, sizeof(version->matchedPath),
                            profile.graphics_path);
            m12_copy_string(version->matchedMd5, sizeof(version->matchedMd5),
                            profile.graphics_md5);
            if (!exclusive)
                m12_cache_dm2_fmtowns_zip_profile(&profile, archive);
            if (exclusive) {
                m12_copy_string(status->runtimeDataDirs[gameIndex],
                                sizeof(status->runtimeDataDirs[gameIndex]), archive);
            }
            admitted = 1;
            break;
        }
    }
    dm2_v1_boot_cleanup(&profile);
    return admitted;
}

enum { M12_DM2_ZIP_CANDIDATES_MAX = 256 };
typedef struct {
    char paths[M12_DM2_ZIP_CANDIDATES_MAX][M12_ASSET_DATA_DIR_CAPACITY];
    size_t count;
} M12_Dm2ZipCandidates;

static int m12_dm2_collect_zip_candidate(M12_Dm2ZipCandidates* list,
                                         const char* directory,
                                         const char* name) {
    char path[M12_ASSET_DATA_DIR_CAPACITY];
    if (!m12_ascii_equals_ignore_case(strrchr(name, '.'), ".zip")) return 1;
    /* PC-9821 is deliberately unsupported. Do not spend startup time opening
     * and authenticating its known package during automatic discovery. */
    if (m12_ascii_contains_ignore_case(name, "PC-9821")) return 1;
    if (!FSP_JoinPath(path, sizeof(path), directory, name)) return -3;
    if (!FSP_FileExists(path)) return 1;
    for (size_t i = 0u; i < list->count; ++i)
        if (strcmp(list->paths[i], path) == 0) return 1;
    if (list->count == M12_DM2_ZIP_CANDIDATES_MAX) return -2;
    m12_copy_string(list->paths[list->count++], sizeof(list->paths[0]), path);
    return 1;
}

/* Poll the shared cancel flag for every entry, but publish progress only in
 * bounded chunks: synchronous progress callbacks can repaint an entire UI. */
static int m12_dm2_directory_progress(M12_ScanProgressContext* progress,
                                       const char* path, size_t* visited) {
    ++*visited;
    if ((progress && progress->options && progress->options->cancelFlag &&
         *progress->options->cancelFlag) || (*visited % 32u) == 0u)
        return m12_scan_progress_update(progress, "enumerating ZIP candidates",
                                          "dm2", path, 0);
    return 1;
}

/* Zero means cancellation; negative results describe only this directory:
 * -1 I/O, -2 candidate limit, -3 path capacity. Roll back its entire unsorted contribution so a
 * directory's enumeration order cannot select an arbitrary partial subset. */
static int m12_dm2_collect_directory_zips(M12_Dm2ZipCandidates* list,
                                          const char* directory,
                                          M12_ScanProgressContext* progress) {
    int result = 1;
    size_t entriesVisited = 0u;
    const size_t previousCount = list->count;
    if (!FSP_DirExists(directory)) return 1;
#ifdef _WIN32
    WIN32_FIND_DATAA entry;
    char pattern[M12_ASSET_DATA_DIR_CAPACITY];
    HANDLE search;
    if (!FSP_JoinPath(pattern, sizeof(pattern), directory, "*")) return -3;
    search = FindFirstFileA(pattern, &entry);
    if (search == INVALID_HANDLE_VALUE)
        return GetLastError() == ERROR_FILE_NOT_FOUND ? 1 : -1;
    do {
        if (strcmp(entry.cFileName, ".") == 0 ||
            strcmp(entry.cFileName, "..") == 0) continue;
        char entryPath[M12_ASSET_DATA_DIR_CAPACITY];
        const char* progressPath = FSP_JoinPath(entryPath, sizeof(entryPath),
                                                 directory, entry.cFileName)
            ? entryPath : directory;
        if (!m12_dm2_directory_progress(progress, progressPath, &entriesVisited)) {
            result = 0;
            break;
        }
        result = m12_dm2_collect_zip_candidate(list, directory, entry.cFileName);
        if (result < 0) break;
    } while (FindNextFileA(search, &entry));
    if (result > 0 && GetLastError() != ERROR_NO_MORE_FILES) result = -1;
    FindClose(search);
#else
    DIR* dir = opendir(directory);
    struct dirent* entry;
    if (!dir) return -1;
    for (;;) {
        /* Candidate stat calls may change errno. Only the immediately
         * preceding readdir determines whether NULL means EOF or failure. */
        errno = 0;
        entry = readdir(dir);
        if (!entry) {
            if (errno != 0) result = -1;
            break;
        }
        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0) continue;
        char entryPath[M12_ASSET_DATA_DIR_CAPACITY];
        const char* progressPath = FSP_JoinPath(entryPath, sizeof(entryPath),
                                                 directory, entry->d_name)
            ? entryPath : directory;
        if (!m12_dm2_directory_progress(progress, progressPath, &entriesVisited)) {
            result = 0;
            break;
        }
        result = m12_dm2_collect_zip_candidate(list, directory, entry->d_name);
        if (result < 0) break;
    }
    if (closedir(dir) != 0 && result > 0) result = -1;
#endif
    if (result <= 0) list->count = previousCount;
    return result;
}

static int m12_dm2_enumerate_zip_directory(M12_Dm2ZipCandidates* list,
                                           const char* directory,
                                           M12_ScanProgressContext* progress) {
    int result;
    if (!m12_scan_progress_update(progress, "enumerating ZIP candidates",
                                    "dm2", directory, 0)) return 0;
    result = m12_dm2_collect_directory_zips(list, directory, progress);
    if (result == 0) return 0;
    if (result < 0) {
        fprintf(stderr, "firestaff: media-discovery-incomplete game=dm2 path=%s reason=%s\n",
                directory, result == -2 ? "candidate-limit" :
                result == -3 ? "path-capacity" : "directory-io");
        return m12_scan_progress_update(progress, "ZIP directory incomplete",
                                          "dm2", directory, 0);
    }
    return 1;
}

static int m12_dm2_zip_candidate_compare(const void* a, const void* b) {
    return strcmp((const char*)a, (const char*)b);
}

/* ZIP names are discovery hints, never edition identities. Bound inventory
 * to immediate roots and their dm2 child, then authenticate complete native
 * profiles in stable path order. The later priority pass owns runtimeDir. */
static int m12_admit_dm2_directory_zips(
    M12_AssetStatus* status, int gameIndex,
    const char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
    size_t rootCount, M12_ScanProgressContext* progress) {
    M12_Dm2ZipCandidates* list;
    int ok = 1;
    if (!m12_scan_progress_update(progress, "enumerating ZIP candidates",
                                    "dm2", NULL, 0)) return 0;
    list = calloc(1u, sizeof(*list));
    if (!list) {
        fprintf(stderr, "firestaff: media-discovery-incomplete game=dm2 path=%s reason=allocation\n",
                rootCount ? roots[0] : "");
        return m12_scan_progress_update(progress, "ZIP inventory incomplete",
                                          "dm2", rootCount ? roots[0] : "", 0);
    }
    for (size_t r = 0u; ok && r < rootCount; ++r) {
        char child[M12_ASSET_DATA_DIR_CAPACITY];
        ok = m12_dm2_enumerate_zip_directory(list, roots[r], progress);
        if (!ok || !FSP_DirExists(roots[r])) continue;
        if (FSP_JoinPath(child, sizeof(child), roots[r], "dm2")) {
            ok = m12_dm2_enumerate_zip_directory(list, child, progress);
        } else {
            fprintf(stderr, "firestaff: media-discovery-incomplete game=dm2 path=%s reason=child-path-capacity\n",
                    roots[r]);
            ok = m12_scan_progress_update(progress, "ZIP directory incomplete",
                                            "dm2", roots[r], 0);
        }
    }
    if (ok) {
        qsort(list->paths, list->count, sizeof(list->paths[0]),
              m12_dm2_zip_candidate_compare);
        for (size_t i = 0u; i < list->count; ++i) {
            if (!m12_scan_progress_update(progress, "authenticating ZIP candidate",
                                            "dm2", list->paths[i], 0)) {
                ok = 0;
                break;
            }
            if (m12_admit_dm2_zip_profile(status, gameIndex, list->paths[i],
                                           0, progress) < 0) {
                ok = 0;
                break;
            }
        }
    }
    free(list);
    return ok;
}

/* The Amiga release is a nested installer, not a ZIP with visible DAT
 * members.  Let the DM2 boot owner perform its bounded RAM-only transport
 * read, then copy only the verified identity receipt into M12.  M12 must not
 * duplicate an LZX decoder or materialize the output as a cache. */
static int m12_admit_dm2_amiga_archive(M12_AssetStatus* status,
                                       int gameIndex,
                                       const char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
                                       size_t rootCount,
                                       const char* preferredArchive) {
    static const char archiveName[] =
        "Dungeon-Master-II-Skullkeep_Amiga_EN.zip";
    size_t rootIndex;
    size_t versionIndex;

    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT ||
        strcmp(g_games[gameIndex].gameId, "dm2") != 0) {
        return 0;
    }
    for (versionIndex = 0u; versionIndex < g_games[gameIndex].versionCount;
         ++versionIndex) {
        if (strcmp(g_games[gameIndex].versions[versionIndex].versionId,
                   "amiga-en") == 0 &&
            status->versions[gameIndex][versionIndex].matched) {
            return 1;
        }
    }
    for (rootIndex = 0u; rootIndex < rootCount; ++rootIndex) {
        char candidates[3][M12_ASSET_DATA_DIR_CAPACITY];
        size_t candidateIndex;
        size_t candidateCount = 0u;
        if (preferredArchive && preferredArchive[0] != '\0' &&
            strstr(preferredArchive, archiveName) != NULL) {
            snprintf(candidates[candidateCount++], sizeof(candidates[0]), "%s",
                     preferredArchive);
        }
        snprintf(candidates[candidateCount++], sizeof(candidates[0]), "%s/%s",
                 roots[rootIndex], archiveName);
        snprintf(candidates[candidateCount++], sizeof(candidates[0]), "%s/dm2/%s",
                 roots[rootIndex], archiveName);
        for (candidateIndex = 0u; candidateIndex < candidateCount; ++candidateIndex) {
            DM2_V1_BootProfile profile;
            if (!FSP_FileExists(candidates[candidateIndex])) {
                continue;
            }
            dm2_v1_boot_profile_init(&profile);
            if (dm2_v1_boot_scan_assets(&profile, candidates[candidateIndex]) != 0 ||
                !profile.assets_verified ||
                profile.platform != DM2_PLATFORM_AMIGA_EN ||
                strcmp(profile.graphics_md5,
                       "1c940ea95703eaea0ecdf84d17e954b9") != 0 ||
                strcmp(profile.dungeon_md5,
                       "719ae78bc124027806c65491a256827d") != 0) {
                dm2_v1_boot_cleanup(&profile);
                continue;
            }
            for (versionIndex = 0u;
                 versionIndex < g_games[gameIndex].versionCount;
                 ++versionIndex) {
                M12_AssetVersionStatus* version =
                    &status->versions[gameIndex][versionIndex];
                if (strcmp(version->versionId, "amiga-en") != 0) {
                    continue;
                }
                version->matched = 1;
                if (preferredArchive &&
                    strcmp(candidates[candidateIndex], preferredArchive) == 0) {
                    size_t clearIndex;
                    /* A direct archive request is an explicit platform
                     * selection. Do not let a PC install beside it become
                     * the launch pair merely because its catalogue row sorts
                     * first. */
                    for (clearIndex = 0u;
                         clearIndex < g_games[gameIndex].versionCount;
                         ++clearIndex) {
                        if (clearIndex != versionIndex) {
                            memset(&status->versions[gameIndex][clearIndex], 0,
                                   sizeof(status->versions[gameIndex][clearIndex]));
                            status->versions[gameIndex][clearIndex].gameId =
                                g_games[gameIndex].versions[clearIndex].gameId;
                            status->versions[gameIndex][clearIndex].versionId =
                                g_games[gameIndex].versions[clearIndex].versionId;
                            status->versions[gameIndex][clearIndex].label =
                                g_games[gameIndex].versions[clearIndex].label;
                            status->versions[gameIndex][clearIndex].shortLabel =
                                g_games[gameIndex].versions[clearIndex].shortLabel;
                        }
                    }
                }
                snprintf(version->matchedPath, sizeof(version->matchedPath),
                         "%s::DM2_archive.LZX/GRAPHICS.DAT",
                         candidates[candidateIndex]);
                snprintf(version->matchedMd5, sizeof(version->matchedMd5),
                         "%s", profile.graphics_md5);
                /* This exact archive pathname is the boot handoff.  Passing
                 * its parent would let a sibling platform win a later
                 * hash scan, which is both wrong and non-deterministic. */
                m12_copy_string(status->runtimeDataDirs[gameIndex],
                                sizeof(status->runtimeDataDirs[gameIndex]),
                                candidates[candidateIndex]);
                dm2_v1_boot_cleanup(&profile);
                return 1;
            }
            dm2_v1_boot_cleanup(&profile);
        }
    }
    return 0;
}

/* Macintosh retail is an HFS filesystem inside a raw MODE1/2352 BIN.  The
 * DM2 boot owner reads that container in RAM; M12 only publishes the same
 * outer ZIP as the selected runtime owner. */
static int m12_admit_dm2_mac_archive(M12_AssetStatus* status,
                                      int gameIndex,
                                      const char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
                                      size_t rootCount,
                                      const char* preferredArchive) {
    static const char *names[] = {
        "Dungeon-Master-II-Skullkeep_Mac_EN.zip",
        "Dungeon-Master-II-Skullkeep_Mac_EN (1).zip"
    };
    size_t r, n, vi;
    int admitted = 0;
    static const char macArchiveFamily[] =
        "Dungeon-Master-II-Skullkeep_Mac_EN";
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT ||
        strcmp(g_games[gameIndex].gameId, "dm2") != 0) return 0;
    /* The general DM2 ZIP pass above already calls the source boot scanner,
     * which recognizes the HFS retail profile and records its verified
     * virtual GRAPHICS.DAT path. Reuse that receipt here instead of inflating
     * the same BIN/Mac ZIP a second time just to publish the outer owner. */
    for (vi = 0; vi < g_games[gameIndex].versionCount; ++vi) {
        M12_AssetVersionStatus* version = &status->versions[gameIndex][vi];
        const char* separator;
        size_t archiveLength;
        if (!version->matched || !version->versionId ||
            strcmp(version->versionId, "mac-en-retail") != 0 ||
            !(separator = strstr(version->matchedPath, "::"))) continue;
        archiveLength = (size_t)(separator - version->matchedPath);
        if (archiveLength == 0U ||
            archiveLength >= sizeof(status->runtimeDataDirs[gameIndex])) {
            continue;
        }
        memcpy(status->runtimeDataDirs[gameIndex], version->matchedPath,
               archiveLength);
        status->runtimeDataDirs[gameIndex][archiveLength] = '\0';
        return 1;
    }
    for (r = 0; r < (rootCount ? rootCount : 1u); ++r) {
        char candidateRoots[2][M12_ASSET_DATA_DIR_CAPACITY];
        size_t candidateRootCount = 0U;
        size_t candidateRootIndex;
        if (r >= rootCount) continue;
        m12_copy_string(candidateRoots[candidateRootCount++],
                        sizeof(candidateRoots[0]), roots[r]);
        /* Retail archives use the documented per-game layout below the
         * shared ~/.firestaff/data root. The general hash scan descends into
         * it, but this HFS container admission is edition-specific and must
         * check the same dm2 child explicitly. */
        if (FSP_DirExists(roots[r]) &&
            FSP_JoinPath(candidateRoots[candidateRootCount],
                         sizeof(candidateRoots[0]), roots[r], "dm2") &&
            FSP_DirExists(candidateRoots[candidateRootCount])) {
            ++candidateRootCount;
        }
        for (candidateRootIndex = 0U;
             candidateRootIndex < candidateRootCount;
             ++candidateRootIndex) {
            for (n = 0; n < sizeof(names) / sizeof(names[0]); ++n) {
                char candidate[M12_ASSET_DATA_DIR_CAPACITY];
                /* Respect an explicitly selected archive from this edition
                 * family even when the user's file manager added a duplicate
                 * suffix, e.g. " (1)". The DM2 boot scanner below authenticates
                 * the complete retail image; the filename only selects which
                 * candidate gets checked and must not make a valid chosen file
                 * fall through to an unrelated sibling archive. When scanning
                 * a data directory, check that same common duplicate name so
                 * a retail archive remains discoverable beside a demo using
                 * the canonical basename. */
                if (preferredArchive && preferredArchive[0] &&
                    strstr(preferredArchive, macArchiveFamily) != NULL) {
                    if (n > 0U) continue;
                    snprintf(candidate, sizeof(candidate), "%s", preferredArchive);
                } else {
                    snprintf(candidate, sizeof(candidate), "%s/%s",
                             candidateRoots[candidateRootIndex], names[n]);
                }
                if (!FSP_FileExists(candidate)) continue;
                DM2_V1_BootProfile profile;
                dm2_v1_boot_profile_init(&profile);
                if (dm2_v1_boot_scan_assets(&profile, candidate) == 0 &&
                    profile.assets_verified &&
                    profile.platform == DM2_PLATFORM_MAC_EN) {
                    const char *version_id = "mac-en-retail";
                    for (vi = 0; vi < g_games[gameIndex].versionCount; ++vi) {
                        M12_AssetVersionStatus *v =
                            &status->versions[gameIndex][vi];
                        if (strcmp(v->versionId, version_id) != 0) continue;
                        v->matched = 1;
                        snprintf(v->matchedPath, sizeof(v->matchedPath),
                                 "%s::HFS/DMFiles/Graphics.dat", candidate);
                        snprintf(v->matchedMd5, sizeof(v->matchedMd5), "%s",
                                 profile.graphics_md5);
                        m12_copy_string(status->runtimeDataDirs[gameIndex],
                                        sizeof(status->runtimeDataDirs[gameIndex]),
                                        candidate);
                        admitted = 1;
                    }
                    dm2_v1_boot_cleanup(&profile);
                    /* Continue scanning in case another copy of the supported
                     * retail archive is present under a sibling data root. */
                    continue;
                }
                dm2_v1_boot_cleanup(&profile);
            }
        }
    }
    return admitted;
}
#endif

static void m12_publish_dm2_fmtowns_required_files(M12_AssetStatus* status,
                                                    int gameIndex) {
    const M12_AssetVersionStatus* version;
    const char* separator;
    size_t i;
    size_t archiveLength;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT ||
        strcmp(g_games[gameIndex].gameId, "dm2") != 0) {
        return;
    }
    version = m12_first_matched_version(status, gameIndex);
    if (!version || !version->versionId ||
        strcmp(version->versionId, "fmtowns-ja") != 0) {
        return;
    }
    separator = strstr(version->matchedPath, "::");
    if (!separator) {
        return;
    }
    archiveLength = (size_t)(separator - version->matchedPath);
    if (archiveLength == 0U) {
        return;
    }
    for (i = 0U; i < status->requiredFileCounts[gameIndex]; ++i) {
        M12_AssetRequiredFileStatus* required =
            &status->requiredFiles[gameIndex][i];
        const char* member = NULL;
        const char* md5 = NULL;
        if (strcmp(required->roleId, "graphics") == 0) {
            member = "DATA/GRAPHICS.DAT";
            md5 = "027ff3b8ddc2c4c4cdda7ada0b0bc46c";
        } else if (strcmp(required->roleId, "dungeon") == 0) {
            member = "DATA/DUNGEON.DAT";
            md5 = "74c7549f174574201988bf936385841a";
        }
        if (!member) {
            continue;
        }
        required->matched = 1;
        snprintf(required->matchedPath, sizeof(required->matchedPath),
                 "%.*s::%s", (int)archiveLength, version->matchedPath, member);
        snprintf(required->matchedHash, sizeof(required->matchedHash), "%s", md5);
    }
}

/* The direct DOS archive reader owns these two members in RAM.  Publish the
 * same selected ZIP paths as the required-file receipt so a verified French
 * or JewelCase edition cannot be dropped after version discovery merely
 * because its DAT files are not loose scan candidates. */
static void m12_publish_dm2_pc_dos_required_files(M12_AssetStatus* status,
                                                   int gameIndex) {
    const M12_AssetVersionStatus* version;
    const char* separator;
    size_t archiveLength;
    size_t i;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT ||
        strcmp(g_games[gameIndex].gameId, "dm2") != 0) {
        return;
    }
    version = m12_first_matched_version(status, gameIndex);
    if (!version || !version->versionId ||
        (strcmp(version->versionId, "pc-en") != 0 &&
         strcmp(version->versionId, "pc-fr") != 0 &&
         strcmp(version->versionId, "pc-jewel") != 0)) {
        return;
    }
    separator = strstr(version->matchedPath, "::");
    if (!separator) return;
    archiveLength = (size_t)(separator - version->matchedPath);
    if (archiveLength == 0U) return;
    /* Publish canonical member locators only when both belong to this
     * archive and their bytes authenticate. Generic scans can also find
     * renamed members or an incomplete archive. Preserve those receipts. */
    {
        char graphics[ASSET_PATH_MAX], dungeon[ASSET_PATH_MAX];
        char graphicsMd5[33], dungeonMd5[33];
        int ng = snprintf(graphics, sizeof(graphics), "%.*s::data/graphics.dat",
                           (int)archiveLength, version->matchedPath);
        int nd = snprintf(dungeon, sizeof(dungeon), "%.*s::data/dungeon.dat",
                           (int)archiveLength, version->matchedPath);
        if (ng < 0 || (size_t)ng >= sizeof(graphics) ||
            nd < 0 || (size_t)nd >= sizeof(dungeon) ||
            !m12_path_md5_hex(graphics, graphicsMd5) ||
            strcmp(graphicsMd5, version->matchedMd5) != 0 ||
            !m12_path_md5_hex(dungeon, dungeonMd5) ||
            strcmp(dungeonMd5, "6caccd7875009e82fe2e28e7f6d6adc0") != 0)
            return;
    }
    for (i = 0U; i < status->requiredFileCounts[gameIndex]; ++i) {
        M12_AssetRequiredFileStatus* required =
            &status->requiredFiles[gameIndex][i];
        const char* member = NULL;
        const char* hash = NULL;
        if (strcmp(required->roleId, "graphics") == 0) {
            member = "data/graphics.dat";
            hash = version->matchedMd5;
        } else if (strcmp(required->roleId, "dungeon") == 0) {
            member = "data/dungeon.dat";
            hash = "6caccd7875009e82fe2e28e7f6d6adc0";
        }
        if (!member) continue;
        required->matched = 1;
        snprintf(required->matchedPath, sizeof(required->matchedPath),
                 "%.*s::%s", (int)archiveLength, version->matchedPath, member);
        snprintf(required->matchedHash, sizeof(required->matchedHash), "%s", hash);
    }
}

static void m12_publish_dm2_mac_required_files(M12_AssetStatus* status,
                                                int gameIndex) {
    const M12_AssetVersionStatus* version;
    const char* separator;
    const char* dungeon_member;
    const char* dungeon_md5;
    size_t archive_length;
    size_t i;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT ||
        strcmp(g_games[gameIndex].gameId, "dm2") != 0) {
        return;
    }
    version = m12_first_matched_version(status, gameIndex);
    if (!version || !version->versionId ||
        strcmp(version->versionId, "mac-en-retail") != 0) {
        return;
    }
    separator = strstr(version->matchedPath, "::");
    if (!separator) {
        return;
    }
    archive_length = (size_t)(separator - version->matchedPath);
    if (archive_length == 0U) {
        return;
    }
    dungeon_member = "HFS/DMFiles/Dungeon.dat";
    dungeon_md5 = "719ae78bc124027806c65491a256827d";
    for (i = 0U; i < status->requiredFileCounts[gameIndex]; ++i) {
        M12_AssetRequiredFileStatus* required =
            &status->requiredFiles[gameIndex][i];
        if (strcmp(required->roleId, "graphics") == 0) {
            required->matched = 1;
            snprintf(required->matchedPath, sizeof(required->matchedPath),
                     "%.*s::%s", (int)archive_length, version->matchedPath,
                     "HFS/DMFiles/Graphics.dat");
            snprintf(required->matchedHash, sizeof(required->matchedHash), "%s",
                     version->matchedMd5);
        } else if (strcmp(required->roleId, "dungeon") == 0) {
            required->matched = 1;
            snprintf(required->matchedPath, sizeof(required->matchedPath),
                     "%.*s::%s", (int)archive_length, version->matchedPath,
                     dungeon_member);
            snprintf(required->matchedHash, sizeof(required->matchedHash), "%s",
                     dungeon_md5);
        }
    }
}

/* ReDMCSB FMTOWNS.H and the F31M CHTWE.EXP/CHTWJ.EXP link manifests keep the
 * two language payloads in CDATA and CJDATA on one raw MODE1/2352 CD.  The
 * retail ZIP wraps that image, so neither payload is a ZIP member that the
 * generic hash walker can see.  Stage the original image as a bounded stream,
 * then accept a language only after GRAPHICS.DAT and DUNGEON.DAT both match
 * registered source hashes. */
/* A retail FM Towns image expands to roughly half a gigabyte.  Its transient
 * image must live inside Firestaff's owned per-edition cache, never beside a
 * user archive or in the system temporary directory. */
#if defined(FIRESTAFF_DEVELOPMENT_MEDIA_EXTRACTION)
static int m12_csb_fmtowns_make_archive_stage_path(const char* gameCacheDir,
                                                   char* path,
                                                   size_t pathSize) {
#ifndef _WIN32
    int descriptor;
    if (gameCacheDir && FSP_CreateDirectoryRecursive(gameCacheDir) &&
        FSP_JoinPath(path, pathSize, gameCacheDir,
                     "FMTOWNS.IMG.stage-XXXXXX")) {
        descriptor = mkstemp(path);
        if (descriptor >= 0) {
            close(descriptor);
            return 1;
        }
    }
#else
    (void)gameCacheDir;
    (void)path;
    (void)pathSize;
#endif
    return 0;
}

static int m12_csb_fmtowns_archive_stage(const char* archivePath,
                                         const char* gameCacheDir,
                                         char* imagePath, size_t imagePathSize,
                                         CSB_V1_FmtownsCdLayout* layout) {
    char virtualPath[M12_ASSET_DATA_DIR_CAPACITY + 64U];
    int extracted = 0;
    if (!archivePath || !imagePath || !layout ||
        !m12_csb_fmtowns_make_archive_stage_path(gameCacheDir, imagePath,
                                                  imagePathSize)) {
        if (imagePath && imagePath[0] != '\0') remove(imagePath);
        return 0;
    }
    /* The Redump ZIP is an IMG, whereas the earlier retail RAR carries the
     * same MODE1/2352 track as a BIN.  Both are real CSB FM Towns packages;
     * use the shared virtual-archive extractor for RAR so its command quoting,
     * tool availability and write-error handling match the hash scanner. */
    if (firestaff_zip_extract_by_suffix_to_path(archivePath, ".img", imagePath) == 0 ||
        firestaff_zip_extract_by_suffix_to_path(archivePath, ".bin", imagePath) == 0) {
        extracted = 1;
    } else if (snprintf(virtualPath, sizeof(virtualPath),
                        "%s::Chaos Strikes Back for FM-Towns.bin", archivePath) <
                   (int)sizeof(virtualPath) &&
               asset_extract_virtual_path(virtualPath, imagePath)) {
        extracted = 1;
    }
    if (!extracted || csb_v1_fmtowns_cd_parse_file(imagePath, layout) != 0) {
        remove(imagePath);
        return 0;
    }
    return 1;
}
#endif

/* Production CSB intake keeps the ZIP as the source of truth and maps its
 * large raw CD image only for the duration of validation. Do not materialize
 * the image in a system temp directory or beside the source archive. */
static int m12_csb_fmtowns_zip_progress(uint64_t completedBytes,
                                        uint64_t totalBytes,
                                        void* userData) {
    unsigned int percent;
    if (totalBytes == 0U) return 1;
    percent = (unsigned int)((completedBytes * 100U) / totalBytes);
    if (percent > 100U) percent = 100U;
    return m12_scan_progress_set_step_percent(
        (M12_ScanProgressContext*)userData, percent);
}

static int m12_csb_fmtowns_archive_read_image(
    const char* archivePath, const char* selectedImageMember,
    uint8_t** outImage, size_t* outImageSize,
    int* outImageMapped,
    CSB_V1_FmtownsCdLayout* layout,
    M12_ScanProgressContext* progress) {
    uint8_t* image = NULL;
    size_t imageSize = 0U;
    char imagePath[M12_ASSET_DATA_DIR_CAPACITY + 64U];
    char alternateImageMember[M12_ASSET_DATA_DIR_CAPACITY];
    char* extension;
    int pathLength;
    int zipResult;
    if (!archivePath || !selectedImageMember || !selectedImageMember[0] ||
        !outImage || !outImageSize || !outImageMapped || !layout) return 0;
    *outImage = NULL;
    *outImageSize = 0U;
    *outImageMapped = 0;
    /* The CUE selects the raw data image.  Do not accept the first IMG/BIN
     * member: multi-track archives also carry CDDA files and archive order
     * is not a source-owned boot contract. */
    if ((pathLength = snprintf(imagePath, sizeof(imagePath), "%s::%s",
                                archivePath, selectedImageMember)) < 0 ||
        (size_t)pathLength >= sizeof(imagePath)) {
        return 0;
    }
    zipResult = firestaff_zip_extract_by_name_mapped_with_progress(
        archivePath, selectedImageMember, &image, &imageSize,
        progress ? m12_csb_fmtowns_zip_progress : NULL, progress);
    if (zipResult == -2) return 0;
    if (zipResult == 0) *outImageMapped = 1;
    if (zipResult != 0 &&
        !asset_read_virtual_path_alloc(imagePath, &image, &imageSize)) {
        /* CUE filenames are case-insensitive on the source DOS filesystem.
         * The preserved RAR spells the BIN suffix in lowercase while its CUE
         * uses uppercase; retry that source-equivalent spelling. */
        snprintf(alternateImageMember, sizeof(alternateImageMember), "%s",
                 selectedImageMember);
        extension = strrchr(alternateImageMember, '.');
        if (!extension || strlen(extension) != 4U) {
            return 0;
        }
        if (extension[1] >= 'A' && extension[1] <= 'Z') extension[1] += 'a' - 'A';
        if (extension[2] >= 'A' && extension[2] <= 'Z') extension[2] += 'a' - 'A';
        if (extension[3] >= 'A' && extension[3] <= 'Z') extension[3] += 'a' - 'A';
        if (strcmp(alternateImageMember, selectedImageMember) == 0 ||
            (pathLength = snprintf(imagePath, sizeof(imagePath), "%s::%s",
                                   archivePath, alternateImageMember)) < 0 ||
            (size_t)pathLength >= sizeof(imagePath) ||
            !asset_read_virtual_path_alloc(imagePath, &image, &imageSize)) {
            if (*outImageMapped) firestaff_zip_free_mapped(image, imageSize);
            else free(image);
            return 0;
        }
    }
    if (csb_v1_fmtowns_cd_parse(image, imageSize, layout) != 0) {
        if (*outImageMapped) firestaff_zip_free_mapped(image, imageSize);
        else free(image);
        *outImageMapped = 0;
        return 0;
    }
    *outImage = image;
    *outImageSize = imageSize;
    return 1;
}

/* The original CUE is the only authority for Red Book boundaries.  Never
 * derive a replacement from the ISO payload or an application track table. */
#if defined(FIRESTAFF_DEVELOPMENT_MEDIA_EXTRACTION)
static int m12_csb_fmtowns_archive_extract_cue(const char* archivePath,
                                               const char* cuePath) {
    char virtualPath[M12_ASSET_DATA_DIR_CAPACITY + 64U];
    if (!archivePath || !cuePath) return 0;
    if (firestaff_zip_extract_by_suffix_to_path(archivePath, ".cue", cuePath) == 0)
        return 1;
    if (snprintf(virtualPath, sizeof(virtualPath),
                 "%s::Chaos Strikes Back for FM-Towns.cue", archivePath) >=
            (int)sizeof(virtualPath)) return 0;
    return asset_extract_virtual_path(virtualPath, cuePath);
}
#endif

static int m12_csb_fmtowns_extract_member_bytes(
    const uint8_t* image, size_t imageSize,
    const CSB_V1_FmtownsCdLayout* layout, const char* directory,
    const char* name, uint8_t** bytes, size_t* byteCount) {
    const CSB_V1_FmtownsCdFile* file;
    uint8_t* out;
    if (!image || !layout || !name || !bytes || !byteCount) return 0;
    *bytes = NULL;
    *byteCount = 0U;
    file = csb_v1_fmtowns_cd_find(layout, directory, name);
    if (!file || file->is_directory || file->size == 0U) return 0;
    out = (uint8_t*)malloc(file->size);
    if (!out || csb_v1_fmtowns_cd_extract(image, imageSize, file, out,
                                          file->size) != 0) {
        free(out);
        return 0;
    }
    *bytes = out;
    *byteCount = file->size;
    return 1;
}

static int m12_csb_fmtowns_dungeon_hash_allowed(const char* md5) {
    static const char* const hashes[] = {
        "6695d2acebce49f95db1d8f3a5c733de",
        "83c56cf1b779e7460a55c9299ebeb04b",
        "7ca51c17ef8bd542ca5f0273672ec1a5",
        NULL
    };
    size_t i;
    if (!md5) return 0;
    for (i = 0U; hashes[i] != NULL; ++i) {
        if (strcmp(md5, hashes[i]) == 0) return 1;
    }
    return 0;
}

static int m12_csb_fmtowns_archive_image_member(
    const char* archivePath, char* imageMember, size_t imageMemberSize) {
    uint8_t* cue = NULL;
    size_t cueSize = 0U;
    char cuePath[M12_ASSET_DATA_DIR_CAPACITY + 64U];
    int ok = 0;
    if (!archivePath || !imageMember || imageMemberSize == 0U) return 0;
    if (firestaff_zip_extract_by_suffix(archivePath, ".cue", &cue,
                                        &cueSize) != 0) {
        if (snprintf(cuePath, sizeof(cuePath),
                     "%s::Chaos Strikes Back for FM-Towns.cue",
                     archivePath) >= (int)sizeof(cuePath) ||
            !asset_read_virtual_path_alloc(cuePath, &cue, &cueSize)) {
            return 0;
        }
    }
    ok = fmtowns_cue_parse_image_member((const char*)cue, cueSize,
                                         imageMember, imageMemberSize);
    free(cue);
    return ok;
}

static int m12_csb_fmtowns_receipt_key(
    char* key, size_t keySize, const char* archivePath,
    const char* imageMember, const char* relativeIdentity) {
    int length;
    if (!key || keySize == 0U || !archivePath || !imageMember ||
        !relativeIdentity) return 0;
    length = snprintf(key, keySize, "%s::%s::firestaff-csb-fmtowns-v1::%s",
                      archivePath, imageMember, relativeIdentity);
    return length >= 0 && (size_t)length < keySize;
}

static int m12_csb_fmtowns_load_receipt(
    const char* archivePath, const char* imageMember,
    char hashes[2][2][33]) {
    static const char receiptMarker[] = "f17a5a1c2e5a4bc38d8d2d1949a991c1";
    static const char* const names[2][2] = {
        {"CDATA/GRAPHICS.DAT", "CDATA/DUNGEON.DAT"},
        {"CJDATA/GRAPHICS.DAT", "CJDATA/DUNGEON.DAT"}
    };
    char key[ASSET_PATH_MAX];
    char marker[33];
    if (!m12_csb_fmtowns_receipt_key(key, sizeof(key), archivePath,
            imageMember, "complete") ||
        !asset_scan_cache_lookup_virtual_md5(key, marker) ||
        strcmp(marker, receiptMarker) != 0) return 0;
    for (size_t language = 0U; language < 2U; ++language) {
        for (size_t role = 0U; role < 2U; ++role) {
            if (!m12_csb_fmtowns_receipt_key(key, sizeof(key), archivePath,
                    imageMember, names[language][role]) ||
                !asset_scan_cache_lookup_virtual_md5(key, hashes[language][role]))
                return 0;
        }
    }
    return 1;
}

static void m12_csb_fmtowns_store_receipt(
    const char* archivePath, const char* imageMember,
    const char hashes[2][2][33]) {
    static const char receiptMarker[] = "f17a5a1c2e5a4bc38d8d2d1949a991c1";
    static const char* const names[2][2] = {
        {"CDATA/GRAPHICS.DAT", "CDATA/DUNGEON.DAT"},
        {"CJDATA/GRAPHICS.DAT", "CJDATA/DUNGEON.DAT"}
    };
    char key[ASSET_PATH_MAX];
    for (size_t language = 0U; language < 2U; ++language) {
        for (size_t role = 0U; role < 2U; ++role) {
            if (m12_csb_fmtowns_receipt_key(key, sizeof(key), archivePath,
                    imageMember, names[language][role])) {
                (void)asset_scan_cache_store_virtual_md5(
                    key, hashes[language][role]);
            }
        }
    }
    if (m12_csb_fmtowns_receipt_key(key, sizeof(key), archivePath,
            imageMember, "complete")) {
        (void)asset_scan_cache_store_virtual_md5(key, receiptMarker);
    }
}

static int m12_csb_fmtowns_publish_language(
    M12_AssetStatus* status, int gameIndex, const char* archivePath,
    size_t languageIndex, const char* graphicsMd5, const char* dungeonMd5) {
    static const char* const versionIds[] = {"fmtowns-en", "fmtowns-ja"};
    static const char* const expectedGraphics[] = {
        "405b757038eea3c263e60f240854d6de",
        "761d6fc588b31aeaaa9caf3725e111b9"
    };
    size_t versionIndex;
    if (!status || !archivePath || languageIndex >= 2U || !graphicsMd5 ||
        !dungeonMd5 || strcmp(graphicsMd5, expectedGraphics[languageIndex]) != 0 ||
        !m12_csb_fmtowns_dungeon_hash_allowed(dungeonMd5)) return 0;
    for (versionIndex = 0U;
         versionIndex < g_games[gameIndex].versionCount; ++versionIndex) {
        M12_AssetVersionStatus* version =
            &status->versions[gameIndex][versionIndex];
        const char* directory = languageIndex == 0U ? "CDATA" : "CJDATA";
        if (strcmp(version->versionId, versionIds[languageIndex]) != 0) continue;
        version->matched = 1;
        snprintf(version->matchedPath, sizeof(version->matchedPath),
                 "%s::%s/GRAPHICS.DAT", archivePath, directory);
        snprintf(version->matchedMd5, sizeof(version->matchedMd5), "%s",
                 graphicsMd5);
        return 1;
    }
    return 0;
}

static const M12_AssetVersionStatus* m12_first_matched_version(
    const M12_AssetStatus* status, int gameIndex);

enum { M12_CSB_FMTOWNS_ZIP_CANDIDATES_MAX = 256 };
typedef struct {
    char paths[M12_CSB_FMTOWNS_ZIP_CANDIDATES_MAX][M12_ASSET_DATA_DIR_CAPACITY];
    size_t count;
} M12_CsbFmtownsZipCandidates;

static int m12_csb_fmtowns_is_zip_name(const char* name) {
    const char* dot = name ? strrchr(name, '.') : NULL;
    return dot && m12_ascii_equals_ignore_case(dot, ".zip");
}

static int m12_csb_fmtowns_add_archive_candidate(
    M12_CsbFmtownsZipCandidates* candidates, const char* path,
    int allowCanonicalRar) {
    static const char canonicalRar[] = "Chaos Strikes Back for FM-Towns.rar";
    const char* leaf;
    const char* slash;
    size_t i;
    if (!candidates || !path || !path[0]) return -3;
    slash = strrchr(path, '/');
    {
        const char* backslash = strrchr(path, '\\');
        if (backslash && (!slash || backslash > slash)) slash = backslash;
    }
    leaf = slash ? slash + 1 : path;
    if ((!m12_csb_fmtowns_is_zip_name(leaf)) &&
        !(allowCanonicalRar && m12_ascii_equals_ignore_case(leaf, canonicalRar))) {
        return 1;
    }
    if (!FSP_FileExists(path) || FSP_DirExists(path)) return 1;
    for (i = 0U; i < candidates->count; ++i) {
        if (m12_ascii_equals_ignore_case(candidates->paths[i], path)) return 1;
    }
    if (candidates->count == M12_CSB_FMTOWNS_ZIP_CANDIDATES_MAX) return -2;
    m12_copy_string(candidates->paths[candidates->count],
                    sizeof(candidates->paths[0]), path);
    ++candidates->count;
    return 1;
}

static int m12_csb_fmtowns_collect_directory_zips(
    M12_CsbFmtownsZipCandidates* candidates, const char* directory,
    M12_ScanProgressContext* progress) {
    int result = 1;
    size_t entriesVisited = 0U;
    const size_t previousCount = candidates ? candidates->count : 0U;
    if (!candidates || !FSP_DirExists(directory)) return 1;
#ifdef _WIN32
    WIN32_FIND_DATAA entry;
    char pattern[M12_ASSET_DATA_DIR_CAPACITY];
    HANDLE search;
    if (!FSP_JoinPath(pattern, sizeof(pattern), directory, "*")) return -3;
    search = FindFirstFileA(pattern, &entry);
    if (search == INVALID_HANDLE_VALUE)
        return GetLastError() == ERROR_FILE_NOT_FOUND ? 1 : -1;
    do {
        char entryPath[M12_ASSET_DATA_DIR_CAPACITY];
        if (strcmp(entry.cFileName, ".") == 0 ||
            strcmp(entry.cFileName, "..") == 0) continue;
        ++entriesVisited;
        if ((progress && progress->options && progress->options->cancelFlag &&
             *progress->options->cancelFlag) || entriesVisited % 32U == 0U) {
            if (!m12_scan_progress_update(progress, "enumerating ZIP candidates",
                                          "csb", directory, 0)) {
                result = 0;
                break;
            }
        }
        if ((entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0U) continue;
        if (!m12_csb_fmtowns_is_zip_name(entry.cFileName)) continue;
        if (!FSP_JoinPath(entryPath, sizeof(entryPath), directory,
                          entry.cFileName)) {
            result = -3;
            break;
        }
        result = m12_csb_fmtowns_add_archive_candidate(candidates, entryPath, 0);
        if (result < 0) break;
    } while (FindNextFileA(search, &entry));
    if (result > 0 && GetLastError() != ERROR_NO_MORE_FILES) result = -1;
    FindClose(search);
#else
    DIR* dir = opendir(directory);
    struct dirent* entry;
    if (!dir) return -1;
    for (;;) {
        errno = 0;
        entry = readdir(dir);
        if (!entry) {
            if (errno != 0) result = -1;
            break;
        }
        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0) continue;
        if (!m12_csb_fmtowns_is_zip_name(entry->d_name)) continue;
        ++entriesVisited;
        if ((progress && progress->options && progress->options->cancelFlag &&
             *progress->options->cancelFlag) || entriesVisited % 32U == 0U) {
            if (!m12_scan_progress_update(progress, "enumerating ZIP candidates",
                                          "csb", directory, 0)) {
                result = 0;
                break;
            }
        }
        char entryPath[M12_ASSET_DATA_DIR_CAPACITY];
        if (!FSP_JoinPath(entryPath, sizeof(entryPath), directory, entry->d_name)) {
            result = -3;
            break;
        }
        if (FSP_DirExists(entryPath)) continue;
        result = m12_csb_fmtowns_add_archive_candidate(candidates, entryPath, 0);
        if (result < 0) break;
    }
    if (closedir(dir) != 0 && result > 0) result = -1;
#endif
    if (result <= 0) candidates->count = previousCount;
    return result;
}

static int m12_admit_csb_fmtowns_archive(M12_AssetStatus* status,
                                         int gameIndex,
                                         const char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
                                         size_t rootCount,
                                         M12_ScanProgressContext* progress) {
    static const char* const archiveNames[] = {
        "Dungeon-Master-Chaos-Strikes-Back-Expansion-Set-1_FM-Towns_JA-EN.zip",
        "Dungeon-Master-Chaos-Strikes-Back-Expansion-Set-1_FM-Towns_JA-EN (1).zip",
        "Chaos Strikes Back for FM-Towns.rar",
        NULL
    };
    static const char* const directories[] = {"CDATA", "CJDATA"};
    size_t rootIndex, archiveIndex, languageIndex;
    int admitted = 0;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT ||
        strcmp(g_games[gameIndex].gameId, "csb") != 0) return 0;
    for (rootIndex = 0U; rootIndex < rootCount; ++rootIndex) {
        char candidateRoots[2][M12_ASSET_DATA_DIR_CAPACITY];
        size_t candidateRootCount = 0U;
        size_t candidateRootIndex;
        m12_copy_string(candidateRoots[candidateRootCount++],
                        sizeof(candidateRoots[0]), roots[rootIndex]);
        /* Normal launcher scans select ~/.firestaff/data, while the
         * documented CSB layout keeps the retail FM Towns archive below
         * data/csb/.  The generic hash walker recurses into that child, but
         * this CD intake owns a whole image and must name its candidate
         * archive explicitly.  Keep a direct archive/file selection exact;
         * only directory roots receive the documented game subdirectory. */
        if (FSP_DirExists(roots[rootIndex]) &&
            FSP_JoinPath(candidateRoots[candidateRootCount],
                         sizeof(candidateRoots[0]), roots[rootIndex], "csb") &&
            FSP_DirExists(candidateRoots[candidateRootCount])) {
            ++candidateRootCount;
        }
        for (candidateRootIndex = 0U;
             candidateRootIndex < candidateRootCount;
             ++candidateRootIndex) {
            M12_CsbFmtownsZipCandidates candidates = {0};
            int selectedFile = FSP_FileExists(candidateRoots[candidateRootIndex]) &&
                               !FSP_DirExists(candidateRoots[candidateRootIndex]);
            if (selectedFile) {
                /* An explicit ZIP is a precise selection. Its basename
                 * locates the file; the CUE, CD layout and authenticated
                 * language hashes below establish CSB identity. Keep the
                 * historical canonical RAR route, without broadening RAR
                 * discovery or relying on its filename for ZIP media. */
                (void)m12_csb_fmtowns_add_archive_candidate(
                    &candidates, candidateRoots[candidateRootIndex], 1);
            } else {
                for (archiveIndex = 0U; archiveNames[archiveIndex] != NULL;
                     ++archiveIndex) {
                    char knownPath[M12_ASSET_DATA_DIR_CAPACITY];
                    if (!FSP_JoinPath(knownPath, sizeof(knownPath),
                                      candidateRoots[candidateRootIndex],
                                      archiveNames[archiveIndex])) continue;
                    (void)m12_csb_fmtowns_add_archive_candidate(
                        &candidates, knownPath, 1);
                }
                {
                    int collectionResult = m12_csb_fmtowns_collect_directory_zips(
                        &candidates, candidateRoots[candidateRootIndex], progress);
                    if (collectionResult == 0) return admitted;
                    /* A directory error or the candidate bound should not
                     * discard known canonical packages. The collector rolls
                     * back only its generic ZIP additions in that case. */
                }
                /* Keep fallback order stable when the filesystem returns
                 * directory entries in a different order. Known names stay
                 * ahead of generic ZIP candidates. */
                size_t genericStart = 0U;
                for (archiveIndex = 0U; archiveNames[archiveIndex] != NULL;
                     ++archiveIndex) {
                    char knownPath[M12_ASSET_DATA_DIR_CAPACITY];
                    if (FSP_JoinPath(knownPath, sizeof(knownPath),
                                     candidateRoots[candidateRootIndex],
                                     archiveNames[archiveIndex]) &&
                        FSP_FileExists(knownPath) && !FSP_DirExists(knownPath)) {
                        ++genericStart;
                    }
                }
                for (size_t i = genericStart + 1U; i < candidates.count; ++i) {
                    char value[M12_ASSET_DATA_DIR_CAPACITY];
                    size_t j = i;
                    m12_copy_string(value, sizeof(value), candidates.paths[i]);
                    while (j > genericStart &&
                           strcmp(candidates.paths[j - 1U], value) > 0) {
                        m12_copy_string(candidates.paths[j],
                                        sizeof(candidates.paths[j]),
                                        candidates.paths[j - 1U]);
                        --j;
                    }
                    m12_copy_string(candidates.paths[j],
                                    sizeof(candidates.paths[j]), value);
                }
            }
            for (archiveIndex = 0U; archiveIndex < candidates.count; ++archiveIndex) {
                const char* archivePath = candidates.paths[archiveIndex];
                char imageMember[M12_ASSET_DATA_DIR_CAPACITY];
                char cachedHashes[2][2][33];
                int cachedReceipt;
                int imageMapped = 0;
                uint8_t* image = NULL;
                size_t imageSize = 0U;
                CSB_V1_FmtownsCdLayout layout;
                if (!m12_scan_progress_update(progress,
                                              "authenticating ZIP candidate",
                                              "csb", archivePath, 0)) {
                    return admitted;
                }
                if (!m12_csb_fmtowns_archive_image_member(
                        archivePath, imageMember, sizeof(imageMember))) {
                    continue;
                }
                cachedReceipt = m12_csb_fmtowns_load_receipt(
                    archivePath, imageMember, cachedHashes);
                if (cachedReceipt) {
                    if (!m12_scan_progress_update(
                            progress, "reusing verified FM Towns media receipt",
                            "csb", archivePath, 0)) return admitted;
                    for (languageIndex = 0U; languageIndex < 2U; ++languageIndex) {
                        admitted |= m12_csb_fmtowns_publish_language(
                            status, gameIndex, archivePath, languageIndex,
                            cachedHashes[languageIndex][0],
                            cachedHashes[languageIndex][1]);
                    }
                    if (admitted) break;
                    continue;
                }
                if (!m12_scan_progress_update(progress,
                                              "authenticating CSB FM Towns image",
                                              "csb", archivePath, 0)) {
                    return admitted;
                }
                if (!m12_csb_fmtowns_archive_read_image(
                        archivePath, imageMember, &image, &imageSize,
                        &imageMapped, &layout, progress)) {
                    if (status->scanProgress.cancelRequested ||
                        status->scanProgress.cancelled) return admitted;
                    continue;
                }
                for (languageIndex = 0U; languageIndex < 2U; ++languageIndex) {
                    for (size_t role = 0U; role < 2U; ++role) {
                        memset(cachedHashes[languageIndex][role], '0', 32U);
                        cachedHashes[languageIndex][role][32] = '\0';
                    }
                }
                for (languageIndex = 0U; languageIndex < 2U; ++languageIndex) {
                uint8_t* graphics = NULL;
                uint8_t* dungeon = NULL;
                size_t graphicsSize = 0U, dungeonSize = 0U;
                if (!m12_csb_fmtowns_extract_member_bytes(
                        image, imageSize, &layout, directories[languageIndex],
                        "GRAPHICS.DAT", &graphics, &graphicsSize) ||
                    !m12_csb_fmtowns_extract_member_bytes(
                        image, imageSize, &layout, directories[languageIndex],
                        "DUNGEON.DAT", &dungeon, &dungeonSize)) {
                    free(graphics);
                    free(dungeon);
                    continue;
                }
                m12_bytes_md5_hex(graphics, graphicsSize,
                                  cachedHashes[languageIndex][0]);
                m12_bytes_md5_hex(dungeon, dungeonSize,
                                  cachedHashes[languageIndex][1]);
                free(graphics);
                free(dungeon);
                admitted |= m12_csb_fmtowns_publish_language(
                    status, gameIndex, archivePath, languageIndex,
                    cachedHashes[languageIndex][0],
                    cachedHashes[languageIndex][1]);
                }
                m12_csb_fmtowns_store_receipt(archivePath, imageMember,
                                              cachedHashes);
                if (imageMapped) firestaff_zip_free_mapped(image, imageSize);
                else free(image);
                /* The parenthesized archive name is a downloader duplicate.
                 * Once one retail image has verified both language payloads,
                 * do not decompress its byte-identical sibling again. */
                if (admitted) break;
            }
            if (admitted) break;
        }
    }
    return admitted;
}

/* A user can retain the original F31 CD as an extracted ISO tree rather than
 * its ZIP/RAR container.  The generic hash walker sees the individual files,
 * but it cannot prove that CDATA and CJDATA share the F31 disc root and its
 * language-owned executables.  Bind that relation here before the generic
 * pass clears version rows, using the same graphics/dungeon hashes as the
 * archive admission path. */
static int m12_admit_csb_fmtowns_loose_tree(
    M12_AssetStatus* status, int gameIndex,
    const char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
    size_t rootCount) {
    static const char* const directories[] = {"CDATA", "CJDATA"};
    static const char* const versionIds[] = {"fmtowns-en", "fmtowns-ja"};
    static const char* const graphicsMd5s[] = {
        "405b757038eea3c263e60f240854d6de",
        "761d6fc588b31aeaaa9caf3725e111b9"
    };
    static const char* const dungeonMd5s[] = {
        "83c56cf1b779e7460a55c9299ebeb04b",
        "7ca51c17ef8bd542ca5f0273672ec1a5"
    };
    static const char* const miniMd5s[] = {
        "a5a82d0bda4c6ac7d55f63a7b4ca3862",
        "dcac9931a5a1f1fd5fbb99ebb89e68d0"
    };
    static const char* const programs[] = {"CHTWE.EXP", "CHTWJ.EXP"};
    size_t rootIndex;
    int admitted = 0;

    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT ||
        strcmp(g_games[gameIndex].gameId, "csb") != 0) {
        return 0;
    }
    for (rootIndex = 0U; rootIndex < rootCount; ++rootIndex) {
        char candidates[3][M12_ASSET_DATA_DIR_CAPACITY];
        size_t candidateCount = 0U;
        size_t candidateIndex;
        m12_copy_string(candidates[candidateCount++], sizeof(candidates[0]),
                        roots[rootIndex]);
        if (FSP_JoinPath(candidates[candidateCount], sizeof(candidates[0]),
                         roots[rootIndex], "csb") &&
            FSP_DirExists(candidates[candidateCount])) {
            ++candidateCount;
        }
        if (FSP_JoinPath(candidates[candidateCount], sizeof(candidates[0]),
                         roots[rootIndex], "csb/fmtowns_iso") &&
            FSP_DirExists(candidates[candidateCount])) {
            ++candidateCount;
        }
        for (candidateIndex = 0U; candidateIndex < candidateCount;
             ++candidateIndex) {
            size_t languageIndex;
            int allLanguages = 1;
            for (languageIndex = 0U; languageIndex < 2U; ++languageIndex) {
                char dataDirectory[M12_ASSET_DATA_DIR_CAPACITY];
                char graphicsPath[M12_ASSET_DATA_DIR_CAPACITY];
                char dungeonPath[M12_ASSET_DATA_DIR_CAPACITY];
                char miniPath[M12_ASSET_DATA_DIR_CAPACITY];
                char programPath[M12_ASSET_DATA_DIR_CAPACITY];
                char graphicsMd5[M12_ASSET_MD5_CAPACITY];
                char dungeonMd5[M12_ASSET_MD5_CAPACITY];
                char miniMd5[M12_ASSET_MD5_CAPACITY];
                size_t versionIndex;
                if (!FSP_JoinPath(dataDirectory, sizeof(dataDirectory),
                                  candidates[candidateIndex],
                                  directories[languageIndex]) ||
                    !FSP_JoinPath(graphicsPath, sizeof(graphicsPath),
                                  dataDirectory, "GRAPHICS.DAT") ||
                    !FSP_JoinPath(dungeonPath, sizeof(dungeonPath),
                                  dataDirectory, "DUNGEON.DAT") ||
                    !FSP_JoinPath(miniPath, sizeof(miniPath),
                                  dataDirectory, "MINI.DAT") ||
                    !FSP_JoinPath(programPath, sizeof(programPath),
                                  candidates[candidateIndex],
                                  programs[languageIndex]) ||
                    !FSP_FileExists(programPath) ||
                    !m12_file_md5_hex(graphicsPath, graphicsMd5) ||
                    !m12_file_md5_hex(dungeonPath, dungeonMd5) ||
                    !m12_file_md5_hex(miniPath, miniMd5) ||
                    strcmp(graphicsMd5, graphicsMd5s[languageIndex]) != 0 ||
                    strcmp(dungeonMd5, dungeonMd5s[languageIndex]) != 0 ||
                    strcmp(miniMd5, miniMd5s[languageIndex]) != 0) {
                    allLanguages = 0;
                    break;
                }
                for (versionIndex = 0U;
                     versionIndex < g_games[gameIndex].versionCount;
                     ++versionIndex) {
                    M12_AssetVersionStatus* version =
                        &status->versions[gameIndex][versionIndex];
                    if (strcmp(version->versionId, versionIds[languageIndex]) != 0) {
                        continue;
                    }
                    version->matched = 1;
                    m12_copy_string(version->matchedPath,
                                    sizeof(version->matchedPath), graphicsPath);
                    m12_copy_string(version->matchedMd5,
                                    sizeof(version->matchedMd5), graphicsMd5);
                    break;
                }
            }
            if (allLanguages) {
                admitted = 1;
                break;
            }
        }
        if (admitted) {
            break;
        }
    }
    return admitted;
}

static void m12_publish_csb_fmtowns_required_files(M12_AssetStatus* status,
                                                    int gameIndex,
                                                    int preferFmtowns) {
    const M12_AssetVersionStatus* version;
    const char* separator;
    char archivePath[M12_ASSET_DATA_DIR_CAPACITY];
    const char* directory;
    const char* dungeonMd5;
    char looseDungeonMd5[M12_ASSET_MD5_CAPACITY];
    size_t i;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT ||
        strcmp(g_games[gameIndex].gameId, "csb") != 0) return;
    version = m12_first_matched_version(status, gameIndex);
    /* A direct CSB scan has already authenticated the F31E/F31J CD pair.
     * Its generic required-file walker is deliberately loose-only so it
     * does not inflate the same CD image again.  A sibling Amiga/Atari
     * package can precede FM Towns in catalogue order, though, and must not
     * hide the just-admitted source pair from the direct launch gate.  The
     * full launcher inventory retains its normal first-match report. */
    if (preferFmtowns) {
        size_t versionIndex;
        for (versionIndex = 0U;
             versionIndex < g_games[gameIndex].versionCount;
             ++versionIndex) {
            const M12_AssetVersionStatus* candidate =
                &status->versions[gameIndex][versionIndex];
            if (candidate->matched && candidate->versionId &&
                (strcmp(candidate->versionId, "fmtowns-en") == 0 ||
                 strcmp(candidate->versionId, "fmtowns-ja") == 0)) {
                version = candidate;
                break;
            }
        }
    }
    if (!version || !version->versionId ||
        (strcmp(version->versionId, "fmtowns-en") != 0 &&
         strcmp(version->versionId, "fmtowns-ja") != 0)) return;
    separator = strstr(version->matchedPath, "::");
    if (!separator) {
        char dataDirectory[M12_ASSET_DATA_DIR_CAPACITY];
        char dungeonPath[M12_ASSET_DATA_DIR_CAPACITY];
        if (!FSP_ParentDir(dataDirectory, sizeof(dataDirectory),
                           version->matchedPath) ||
            !FSP_JoinPath(dungeonPath, sizeof(dungeonPath), dataDirectory,
                          "DUNGEON.DAT") ||
            !m12_file_md5_hex(dungeonPath, looseDungeonMd5)) {
            return;
        }
        for (i = 0U; i < status->requiredFileCounts[gameIndex]; ++i) {
            M12_AssetRequiredFileStatus* required =
                &status->requiredFiles[gameIndex][i];
            if (strcmp(required->roleId, "graphics") == 0) {
                required->matched = 1;
                m12_copy_string(required->matchedPath,
                                sizeof(required->matchedPath),
                                version->matchedPath);
                m12_copy_string(required->matchedHash,
                                sizeof(required->matchedHash),
                                version->matchedMd5);
            } else if (strcmp(required->roleId, "dungeon") == 0 &&
                       strcmp(looseDungeonMd5, strcmp(version->versionId,
                           "fmtowns-en") == 0
                           ? "83c56cf1b779e7460a55c9299ebeb04b"
                           : "7ca51c17ef8bd542ca5f0273672ec1a5") == 0) {
                required->matched = 1;
                m12_copy_string(required->matchedPath,
                                sizeof(required->matchedPath), dungeonPath);
                m12_copy_string(required->matchedHash,
                                sizeof(required->matchedHash), looseDungeonMd5);
            }
        }
        return;
    }
    if ((size_t)(separator - version->matchedPath) >= sizeof(archivePath)) return;
    memcpy(archivePath, version->matchedPath,
           (size_t)(separator - version->matchedPath));
    archivePath[separator - version->matchedPath] = '\0';
    directory = strcmp(version->versionId, "fmtowns-en") == 0 ? "CDATA" : "CJDATA";
    /* Admission has just extracted and checked this language pair.  Do not
     * inflate the half-gigabyte image again merely to publish its two known
     * required-file receipts. */
    dungeonMd5 = strcmp(version->versionId, "fmtowns-en") == 0
        ? "83c56cf1b779e7460a55c9299ebeb04b"
        : "7ca51c17ef8bd542ca5f0273672ec1a5";
    for (i = 0U; i < status->requiredFileCounts[gameIndex]; ++i) {
        M12_AssetRequiredFileStatus* required = &status->requiredFiles[gameIndex][i];
        const char* name = NULL;
        const char* md5 = NULL;
        if (strcmp(required->roleId, "graphics") == 0) {
            name = "GRAPHICS.DAT";
            md5 = version->matchedMd5;
        } else if (strcmp(required->roleId, "dungeon") == 0) {
            name = "DUNGEON.DAT";
            md5 = dungeonMd5;
        }
        if (!name) continue;
        required->matched = 1;
        snprintf(required->matchedPath, sizeof(required->matchedPath),
                 "%s::%s/%s", archivePath, directory, name);
        snprintf(required->matchedHash, sizeof(required->matchedHash), "%s", md5);
    }
}
#ifndef FIRESTAFF_ASSET_STATUS_TESTING
static void m12_publish_dm2_amiga_required_files(M12_AssetStatus* status,
                                                  int gameIndex) {
    const M12_AssetVersionStatus* version = NULL;
    size_t versionIndex;
    size_t requiredIndex;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT ||
        strcmp(g_games[gameIndex].gameId, "dm2") != 0) {
        return;
    }
    /* Required rows describe the launch selection.  Do not replace an
     * already selected PC/FM Towns pair merely because another archive was
     * discovered beside it. */
    version = m12_first_matched_version(status, gameIndex);
    if (!version || !version->versionId ||
        strcmp(version->versionId, "amiga-en") != 0) {
        return;
    }
    for (versionIndex = 0u; versionIndex < g_games[gameIndex].versionCount;
         ++versionIndex) {
        if (strcmp(status->versions[gameIndex][versionIndex].versionId,
                   "amiga-en") == 0 &&
            status->versions[gameIndex][versionIndex].matched) {
            version = &status->versions[gameIndex][versionIndex];
            break;
        }
    }
    if (!m12_path_is_virtual_asset(version->matchedPath)) {
        return;
    }
    for (requiredIndex = 0u;
         requiredIndex < status->requiredFileCounts[gameIndex];
         ++requiredIndex) {
        M12_AssetRequiredFileStatus* required =
            &status->requiredFiles[gameIndex][requiredIndex];
        const char* member = NULL;
        const char* hash = NULL;
        if (strcmp(required->roleId, "graphics") == 0) {
            member = "GRAPHICS.DAT";
            hash = "1c940ea95703eaea0ecdf84d17e954b9";
        } else if (strcmp(required->roleId, "dungeon") == 0) {
            member = "DUNGEON.DAT";
            hash = "719ae78bc124027806c65491a256827d";
        }
        if (!member) {
            continue;
        }
        required->matched = 1;
        snprintf(required->matchedPath, sizeof(required->matchedPath),
                 "%s::DM2_archive.LZX/%s",
                 status->runtimeDataDirs[gameIndex], member);
        snprintf(required->matchedHash, sizeof(required->matchedHash), "%s", hash);
    }
}
#endif

static void m12_copy_string(char* out, size_t outSize, const char* value) {
    if (!out || outSize == 0U) {
        return;
    }
    if (!value) {
        value = "";
    }
    snprintf(out, outSize, "%s", value);
}

static int m12_same_path(const char* a, const char* b) {
    return a && b && strcmp(a, b) == 0;
}

static int m12_char_lower(int c) {
    return (c >= 'A' && c <= 'Z') ? (c - 'A' + 'a') : c;
}

static int m12_ascii_equals_ignore_case(const char* a, const char* b) {
    if (!a || !b) {
        return 0;
    }
    while (*a != '\0' && *b != '\0') {
        if (m12_char_lower((unsigned char)*a) !=
            m12_char_lower((unsigned char)*b)) {
            return 0;
        }
        ++a;
        ++b;
    }
    return *a == '\0' && *b == '\0';
}

static int m12_ascii_contains_ignore_case(const char* text, const char* needle) {
    size_t needleLength;
    if (!text || !needle || !needle[0]) return 0;
    needleLength = strlen(needle);
    for (; *text; ++text) {
        size_t i;
        for (i = 0; i < needleLength; ++i) {
            if (!text[i] || m12_char_lower((unsigned char)text[i]) !=
                            m12_char_lower((unsigned char)needle[i])) break;
        }
        if (i == needleLength) return 1;
    }
    return 0;
}

static const char* m12_path_leaf(const char* path) {
    const char* slash;
    const char* backslash;
    const char* leaf;
    if (!path || path[0] == '\0') {
        return "";
    }
    slash = strrchr(path, '/');
    backslash = strrchr(path, '\\');
    leaf = path;
    if (slash && slash + 1 > leaf) {
        leaf = slash + 1;
    }
    if (backslash && backslash + 1 > leaf) {
        leaf = backslash + 1;
    }
    return leaf;
}

static int m12_is_known_game_data_leaf(const char* leaf) {
    return m12_ascii_equals_ignore_case(leaf, "dm1") ||
           m12_ascii_equals_ignore_case(leaf, "dm1-multilingual") ||
           m12_ascii_equals_ignore_case(leaf, "csb") ||
           m12_ascii_equals_ignore_case(leaf, "dm2") ||
           m12_ascii_equals_ignore_case(leaf, "nexus") ||
           m12_ascii_equals_ignore_case(leaf, "theron");
}

static const char* m12_basename_ptr(const char* path) {
    const char* base = path;
    const char* p;
    if (!path) {
        return "";
    }
    for (p = path; *p != '\0'; ++p) {
        if (*p == '/' || *p == '\\') {
            base = p + 1;
        }
    }
    return base;
}

static int m12_path_tail_equals(const char* path, const char* name) {
    return m12_ascii_equals_ignore_case(m12_basename_ptr(path), name);
}

static const char* const* m12_fast_candidate_subdirs_for_game(const char* gameId) {
    static const char* const dm1Subdirs[] = {
        "dm1",
        "dm1/dos_extract/Dungeon-Master_DOS_EN_Version-34/DATA",
        "dm1/dos_extract/Dungeon-Master_DOS_EN_Version-34",
        "dm1/DATA",
        "dos_extract/Dungeon-Master_DOS_EN_Version-34/DATA",
        "dos_extract/Dungeon-Master_DOS_EN_Version-34",
        "DATA",
        "dm1-multilingual",
        "",
        NULL
    };
    static const char* const csbSubdirs[] = {"csb", "", NULL};
    static const char* const dm2Subdirs[] = {"dm2", "", NULL};
    static const char* const nexusSubdirs[] = {"nexus", "", NULL};
    static const char* const theronSubdirs[] = {
        "theron-extras/japan", "theron-extras/usa",
        "theron", "theron/jp", "theron/us", "", NULL
    };
    if (!gameId) {
        return NULL;
    }
    if (strcmp(gameId, "dm1") == 0) {
        return dm1Subdirs;
    }
    if (strcmp(gameId, "csb") == 0) {
        return csbSubdirs;
    }
    if (strcmp(gameId, "dm2") == 0) {
        return dm2Subdirs;
    }
    if (strcmp(gameId, "nexus") == 0) {
        return nexusSubdirs;
    }
    if (strcmp(gameId, "theron") == 0) {
        return theronSubdirs;
    }
    return NULL;
}

static int m12_join_optional_subdir(char* out,
                                    size_t outSize,
                                    const char* root,
                                    const char* subdir) {
    if (!out || outSize == 0U || !root || root[0] == '\0') {
        return 0;
    }
    if (!subdir || subdir[0] == '\0') {
        m12_copy_string(out, outSize, root);
        return 1;
    }
    return FSP_JoinPath(out, outSize, root, subdir);
}

static int m12_path_is_virtual_asset(const char* path) {
    return path && strstr(path, "::") != NULL;
}

/* Generic hash discovery alone cannot establish a native packed owner.
 * Revalidate the selected original archive before publishing its runtime root. */
static int m12_dm2_virtual_path_has_native_owner(
    const M12_AssetVersionStatus* version) {
    if (!version || !version->versionId ||
        !m12_path_is_virtual_asset(version->matchedPath)) return 0;
#ifndef FIRESTAFF_ASSET_STATUS_TESTING
    {
        const char* separator = strstr(version->matchedPath, "::");
        size_t n = (size_t)(separator - version->matchedPath);
        char archive[M12_ASSET_DATA_DIR_CAPACITY];
        DM2_V1_BootProfile profile;
        int admitted;
        if (n == 0u || n >= sizeof(archive)) return 0;
        memcpy(archive, version->matchedPath, n);
        archive[n] = '\0';
        if (!m12_ascii_equals_ignore_case(strrchr(archive, '.'), ".zip") ||
            !FSP_FileExists(archive)) return 0;
        dm2_v1_boot_profile_init(&profile);
        admitted = dm2_v1_boot_scan_assets(&profile, archive) == 0 &&
            m12_dm2_profile_has_exact_zip_owner(&profile, archive) &&
            strcmp(profile.version_id, version->versionId) == 0 &&
            strcmp(profile.graphics_md5, version->matchedMd5) == 0 &&
            strcmp(profile.graphics_path, version->matchedPath) == 0;
        dm2_v1_boot_cleanup(&profile);
        return admitted;
    }
#else
    if ((strcmp(version->versionId, "pc-en") == 0 ||
         strcmp(version->versionId, "pc-fr") == 0 ||
         strcmp(version->versionId, "pc-jewel") == 0) &&
        strstr(version->matchedPath, "Dungeon-Master-II-Skullkeep_DOS_") != NULL)
        return 1;
    if (strcmp(version->versionId, "fmtowns-ja") == 0 &&
        strstr(version->matchedPath,
               "Dungeon-Master-II-Skullkeep_FM-Towns_JA.zip") != NULL) {
        return 1;
    }
    if (strcmp(version->versionId, "amiga-en") == 0 &&
        strstr(version->matchedPath,
               "Dungeon-Master-II-Skullkeep_Amiga_EN.zip") != NULL) {
        return 1;
    }
    return strcmp(version->versionId, "mac-en-retail") == 0 &&
           strstr(version->matchedPath,
                  "Dungeon-Master-II-Skullkeep_Mac_EN") != NULL;
#endif
}

/* Production must never turn a packed game file into a second game-data
 * tree.  Archive members remain the authenticated source locator; callers
 * that support the format read them through their bounded in-memory reader.
 * Disk materialization is available only in an explicitly opted-in
 * development build; test fixtures must exercise the same no-copy contract. */
static int m12_source_runtime_root(const char* matchedPath,
                                   char* outPath, size_t outPathSize) {
    const char* separator;
    const char* extension;
    size_t length;
    if (!matchedPath || !matchedPath[0] || !outPath || outPathSize == 0U) {
        return 0;
    }
    outPath[0] = '\0';
    extension = strrchr(matchedPath, '.');
    if (!strstr(matchedPath, "::") && extension &&
        m12_ascii_equals_ignore_case(extension, ".cue")) {
        m12_copy_string(outPath, outPathSize, matchedPath);
        return 1;
    }
    separator = strstr(matchedPath, "::");
    if (separator) {
        length = (size_t)(separator - matchedPath);
        if (length == 0U || length >= outPathSize) return 0;
        memcpy(outPath, matchedPath, length);
        outPath[length] = '\0';
        return 1;
    }
    return FSP_ParentDir(outPath, outPathSize, matchedPath);
}

#if !defined(FIRESTAFF_DEVELOPMENT_MEDIA_EXTRACTION)
static int m12_publish_source_runtime_root(M12_AssetStatus* status,
                                           int gameIndex) {
    const M12_AssetVersionStatus* version;
    char sourceRoot[M12_ASSET_DATA_DIR_CAPACITY];
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT) {
        return 0;
    }
    version = m12_first_matched_version(status, gameIndex);
    if (!version || !m12_source_runtime_root(version->matchedPath,
                                             sourceRoot, sizeof(sourceRoot))) {
        return 0;
    }
    m12_copy_string(status->runtimeDataDirs[gameIndex],
                    sizeof(status->runtimeDataDirs[gameIndex]), sourceRoot);
    return 1;
}
#endif

static void m12_classify_theron_media_path(M12_AssetStatus* status,
                                           const char* path) {
    FirestaffTheronMediaStatus media;
    if (!status || !path || path[0] == '\0' || m12_path_is_virtual_asset(path)) {
        return;
    }
    if (FirestaffTheronMedia_ClassifyPath(path, &media) == 0) {
        status->theronMedia = media;
    }
}

static void m12_classify_theron_media_dir(M12_AssetStatus* status,
                                          const char* root) {
    FirestaffTheronMediaStatus media;
    if (!status || !root || root[0] == '\0') {
        return;
    }
    if (FirestaffTheronMedia_ClassifyDirectory(root, &media) == 0) {
        status->theronMedia = media;
        status->originalFileCandidateFound = 1;
    }
}

static void m12_refresh_theron_media_status(
    M12_AssetStatus* status,
    const char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
    size_t rootCount) {
    int theronIndex = m12_game_index_from_id("theron");
    const M12_AssetVersionStatus* version;
    size_t rootIndex;
    if (!status || theronIndex < 0) {
        return;
    }
    FirestaffTheronMedia_Init(&status->theronMedia);
    version = m12_first_matched_version(status, theronIndex);
    if (version && version->matchedPath[0] != '\0') {
        const M12_AssetRequiredFileStatus* track02Required = NULL;
        size_t requiredIndex;
        for (requiredIndex = 0U;
             requiredIndex < status->requiredFileCounts[theronIndex];
             ++requiredIndex) {
            const M12_AssetRequiredFileStatus* candidate =
                &status->requiredFiles[theronIndex][requiredIndex];
            if (candidate->roleId &&
                strcmp(candidate->roleId, "track02") == 0 &&
                candidate->matched && candidate->sourcePath[0] != '\0') {
                track02Required = candidate;
                break;
            }
        }
        /* A full-disc CloneCD CUE names the original BIN as Track 02 while
         * strict intake publishes a hash-verified Track 02-only virtual slice.
         * Rebind the original CUE metadata only after revalidating that its
         * Track 02 slice still hashes to the selected catalogue edition. */
        if (track02Required) {
            const char* sourceExtension = strrchr(track02Required->sourcePath,
                                                  '.');
            Theron_V1Track02RawMediaIntakeReceipt sourceIntake;
            FirestaffTheronMediaStatus sourceMedia;
            if (sourceExtension &&
                m12_ascii_equals_ignore_case(sourceExtension, ".cue") &&
                theron_v1_track02_raw_media_intake_discover(
                    track02Required->sourcePath, &sourceIntake) &&
                sourceIntake.status == THERON_V1_TRACK02_MEDIA_INTAKE_READY &&
                strcmp(sourceIntake.track02_md5, version->matchedMd5) == 0 &&
                FirestaffTheronMedia_ClassifyPath(
                    track02Required->sourcePath, &sourceMedia) == 0 &&
                sourceMedia.paired_track01_track02 &&
                sourceMedia.has_valid_track02_mode1) {
                m12_copy_string(sourceMedia.track02_path,
                                sizeof(sourceMedia.track02_path),
                                sourceIntake.payload_path);
                m12_copy_string(sourceMedia.candidate_path,
                                sizeof(sourceMedia.candidate_path),
                                sourceIntake.payload_path);
                status->theronMedia = sourceMedia;
                return;
            }
        }
        /* Prefer the strict CUE that declares the hash-verified payload
         * (provenance match in the payload's own directory first, then the
         * scan roots); only then fall back to classifying the payload
         * itself. df88dbda4/1750ad9ea dropped the cue-pair stage and lost
         * CUE provenance for raw Track 02 payloads. */
        char parent[M12_ASSET_DATA_DIR_CAPACITY];
        if (FSP_ParentDir(parent, sizeof(parent), version->matchedPath) &&
            FirestaffTheronMedia_FindCuePairForTrack02(parent,
                                                        version->matchedPath,
                                                        &status->theronMedia) == 0) {
            return;
        }
        for (rootIndex = 0U; rootIndex < rootCount; ++rootIndex) {
            if (FirestaffTheronMedia_FindCuePairForTrack02(
                    roots[rootIndex], version->matchedPath,
                    &status->theronMedia) == 0) {
                return;
            }
        }
        m12_classify_theron_media_path(status, version->matchedPath);
        if (status->theronMedia.layout != FIRESTAFF_THERON_MEDIA_LAYOUT_UNKNOWN) {
            return;
        }
    }
    for (rootIndex = 0U; rootIndex < rootCount; ++rootIndex) {
        m12_classify_theron_media_dir(status, roots[rootIndex]);
        if (status->theronMedia.layout != FIRESTAFF_THERON_MEDIA_LAYOUT_UNKNOWN) {
            return;
        }
    }
}

static int m12_theron_version_index_for_md5(const char* md5);
static void m12_apply_required_game_availability(M12_AssetStatus* status,
                                                 int gameIndex,
                                                 int available);
static int m12_prepare_runtime_media_owner(M12_AssetStatus* status,
                                           int gameIndex);

enum { M12_THERON_ORIGINAL_ZIP_COUNT = 2 };

/* Find one edition's original archive in ROOT or ROOT/theron and verify the
 * Track 02 inside it. Returns its catalogue row, or -1. */
static int m12_find_theron_original_zip(const char *root,unsigned edition,
    FirestaffTheronMediaStatus *media,char md5[M12_ASSET_MD5_CAPACITY],
    char directory[M12_ASSET_DATA_DIR_CAPACITY])
{
    static const char *const names[M12_THERON_ORIGINAL_ZIP_COUNT]={
        "Dungeon-Master-Therons-Quest_TurboGrafx-CD_EN.zip",
        "Dungeon-Master-Therons-Quest_TurboGrafx-CD_JA_Rev-1.zip"
    };
    static const char *const hashes[M12_THERON_ORIGINAL_ZIP_COUNT]={
        THERON_TRACK02_MD5_US_CLONECD_BIN,THERON_TRACK02_MD5_JP_BIN
    };
    char nested[M12_ASSET_DATA_DIR_CAPACITY],archive[M12_ASSET_DATA_DIR_CAPACITY];
    const char *dirs[2]={root,NULL};
    if (!root || edition>=M12_THERON_ORIGINAL_ZIP_COUNT || !FSP_DirExists(root)) return -1;
    if (FSP_JoinPath(nested,sizeof nested,root,"theron")) dirs[1]=nested;
    for (unsigned d=0;d<2;d++) {
        if (!dirs[d] || !FSP_JoinPath(archive,sizeof archive,dirs[d],names[edition]) ||
            !FSP_FileExists(archive) || FirestaffTheronMedia_ClassifyZip(archive,media)!=0 ||
            !media->track02_path[0] || !m12_file_md5_hex(media->track02_path,md5) ||
            strcmp(md5,hashes[edition])!=0) continue;
        m12_copy_string(directory,M12_ASSET_DATA_DIR_CAPACITY,dirs[d]);
        return m12_theron_version_index_for_md5(md5);
    }
    return -1;
}

/* Enter a verified Track 02 into its catalogue row of a whole-library scan.
 * An edition that was already found keeps its row. */
static void m12_admit_theron_package(M12_AssetStatus *status,int gameIndex,
    int versionIndex,const char *payloadPath,const char *sourcePath,const char *md5)
{
    M12_AssetVersionStatus *version;
    size_t requiredIndex;
    if (versionIndex<0 || (size_t)versionIndex>=M12_ASSET_MAX_VERSIONS_PER_GAME) return;
    version=&status->versions[gameIndex][versionIndex];
    if (version->matched) return;
    version->matched=1;
    m12_copy_string(version->matchedPath,sizeof(version->matchedPath),payloadPath);
    m12_copy_string(version->matchedMd5,sizeof(version->matchedMd5),md5);
    for (requiredIndex=0U;requiredIndex<status->requiredFileCounts[gameIndex];++requiredIndex) {
        M12_AssetRequiredFileStatus *required=&status->requiredFiles[gameIndex][requiredIndex];
        if (!required->roleId || strcmp(required->roleId,"track02")!=0 || required->matched) continue;
        required->matched=1;
        m12_copy_string(required->matchedPath,sizeof(required->matchedPath),payloadPath);
        m12_copy_string(required->sourcePath,sizeof(required->sourcePath),sourcePath);
        m12_copy_string(required->matchedHash,sizeof(required->matchedHash),md5);
        break;
    }
    status->originalFileCandidateFound=1;
    (void)m12_prepare_runtime_media_owner(status,gameIndex);
    m12_apply_required_game_availability(status,gameIndex,1);
}

/* The same American disc image, unpacked beside its .ccd and .sub. */
static int m12_find_theron_original_clonecd(const char *root,
    char track02[M12_ASSET_DATA_DIR_CAPACITY],char md5[M12_ASSET_MD5_CAPACITY])
{
    static const char *const folders[]={"","theron","theron/us"};
    for (unsigned f=0;root && f<sizeof folders/sizeof folders[0];f++) {
        char folder[M12_ASSET_DATA_DIR_CAPACITY],ccd[M12_ASSET_DATA_DIR_CAPACITY];
        char img[M12_ASSET_DATA_DIR_CAPACITY],sub[M12_ASSET_DATA_DIR_CAPACITY];
        TheronV1CdToc toc;
        if (folders[f][0]) {
            if (!FSP_JoinPath(folder,sizeof folder,root,folders[f])) continue;
        } else m12_copy_string(folder,sizeof folder,root);
        if (FSP_JoinPath(ccd,sizeof ccd,folder,
                "Dungeon Master - Theron's Quest (USA).ccd") && FSP_FileExists(ccd) &&
            theron_v1_native_clonecd_paths_us(ccd,img,sizeof img,sub,sizeof sub,
                track02,M12_ASSET_DATA_DIR_CAPACITY,&toc) &&
            m12_file_md5_hex(track02,md5) &&
            !strcmp(md5,THERON_TRACK02_MD5_US_CLONECD_BIN))
            return m12_theron_version_index_for_md5(md5);
    }
    return -1;
}

/* The original archives, as they are downloaded, in a whole-library scan. The
 * generic hash pass cannot see a track inside a full disc image. */
static void m12_scan_theron_original_zip_packages(
    M12_AssetStatus *status,
    const char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
    size_t rootCount)
{
    static const char *const hashes[M12_THERON_ORIGINAL_ZIP_COUNT]={
        THERON_TRACK02_MD5_US_CLONECD_BIN,THERON_TRACK02_MD5_JP_BIN
    };
    int gameIndex=m12_game_index_from_id("theron");
    if (!status || gameIndex<0) return;
    for (unsigned edition=0;edition<M12_THERON_ORIGINAL_ZIP_COUNT;edition++) {
        int row=m12_theron_version_index_for_md5(hashes[edition]);
        for (size_t i=0U;i<rootCount && row>=0 &&
                !status->versions[gameIndex][row].matched;++i) {
            FirestaffTheronMediaStatus media;
            char md5[M12_ASSET_MD5_CAPACITY],directory[M12_ASSET_DATA_DIR_CAPACITY];
            int version=m12_find_theron_original_zip(roots[i],edition,&media,md5,directory);
            if (version>=0) m12_admit_theron_package(status,gameIndex,version,
                media.track02_path,media.track02_path,md5);
            else if (edition==0 && (version=m12_find_theron_original_clonecd(
                    roots[i],media.track02_path,md5))>=0)
                m12_admit_theron_package(status,gameIndex,version,
                    media.track02_path,media.track02_path,md5);
        }
    }
}

/* CUE-backed Theron releases may store Track 02 under a filename that is
 * intentionally not a canonical loose-file candidate (for example a full
 * CloneCD disc image). Admit only media that passes strict, hash-bound intake,
 * retain the original CUE as immutable source provenance, and publish the
 * verified Track 02 payload into its catalogue row. Never unpack an archive
 * or replace another already-discovered edition. */
static void m12_scan_theron_cue_packages(
    M12_AssetStatus* status,
    const char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
    size_t rootCount) {
    int gameIndex = m12_game_index_from_id("theron");
    size_t rootIndex;
    if (!status || gameIndex < 0) return;
    for (rootIndex = 0U; rootIndex < rootCount; ++rootIndex) {
        {
            char cuePaths[64][FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
            int cueCount = FirestaffTheronMedia_CollectCuePaths(
                roots[rootIndex], cuePaths, (int)(sizeof(cuePaths) / sizeof(cuePaths[0])));
            int cueIndex;
            for (cueIndex = 0; cueIndex < cueCount; ++cueIndex) {
                Theron_V1Track02RawMediaIntakeReceipt intake;
                if (!theron_v1_track02_raw_media_intake_discover(
                        cuePaths[cueIndex], &intake) ||
                    intake.status != THERON_V1_TRACK02_MEDIA_INTAKE_READY) {
                    continue;
                }
                m12_admit_theron_package(status, gameIndex,
                    m12_theron_version_index_for_md5(intake.track02_md5),
                    intake.payload_path, cuePaths[cueIndex], intake.track02_md5);
            }
        }
    }
}

/* The scanner is the sole authority that pairs a CUE declaration with the
 * hash-matched payload.  Keep the IPL receipt bounded to the bootstrap span;
 * a full-disc CloneCD CUE resolves to a byte-exact virtual slice of the
 * authenticated source BIN, not generated or copied game content. */
static void m12_refresh_theron_track02_loader_receipt(M12_AssetStatus* status) {
    const M12_AssetVersionStatus* version;
    unsigned char* bytes;
    size_t byteCount = 0U;
    size_t required;
    size_t raw_index01_sector;
    Theron_Track02StartupLoaderReceipt* receipt;
    int theronIndex = m12_game_index_from_id("theron");

    if (!status || theronIndex < 0) return;
    receipt = &status->theronTrack02LoaderReceipt;
    memset(receipt, 0, sizeof(*receipt));
    version = m12_first_matched_version(status, theronIndex);
    if (!version || !version->matched ||
        !status->theronMedia.paired_track01_track02 ||
        status->theronMedia.track02_mode1_sector_bytes != 2352 ||
        status->theronMedia.cue_path[0] == '\0' ||
        status->theronMedia.track02_path[0] == '\0' ||
        strcmp(version->matchedPath, status->theronMedia.track02_path) != 0 ||
        theron_v1_track02_variant_for_md5(version->matchedMd5) ==
            THERON_TRACK02_VARIANT_UNKNOWN) return;
    {
        Theron_Track02Variant variant =
            theron_v1_track02_variant_for_md5(version->matchedMd5);
        if (variant == THERON_TRACK02_VARIANT_JP_BIN) {
            raw_index01_sector = THERON_TRACK02_IPL_JP_INDEX01_RAW_SECTOR;
        } else if (variant == THERON_TRACK02_VARIANT_US_CLONECD_RAW) {
            raw_index01_sector = 0U;
        } else if (variant == THERON_TRACK02_VARIANT_US_BIN) {
            raw_index01_sector = THERON_TRACK02_IPL_US_INDEX01_RAW_SECTOR;
        } else {
            return;
        }
    }

    /* This receipt is exclusively the raw MODE1/2352 IPL path. A valid
     * MODE1/2048 CUE payload is still a launchable hash-verified Track 02,
     * but must use its existing ISO route rather than being mislabeled as a
     * broken raw BIN or receiving a fabricated sector wrapper. The raw BIN
     * IPL records are relative to Track 02 INDEX 01. The
     * verified JP/US CUEs place that index at raw sectors 224/225, so the
     * scanner must retain the pregap as well as the stage-two body. */
    required = (raw_index01_sector +
                (size_t)THERON_TRACK02_IPL_STAGE2_RECORD +
                (size_t)THERON_TRACK02_IPL_STAGE2_SECTOR_COUNT) *
               THERON_TRACK02_RAW_SECTOR_BYTES;
    if (!asset_read_path_alloc(version->matchedPath, &bytes, &byteCount) ||
        !bytes || byteCount < required) {
        free(bytes);
        return;
    }
    if (theron_v1_track02_find_ipl_loader(bytes, required,
                                           version->matchedMd5,
                                           &receipt->ipl_loader) ==
        THERON_TRACK02_SIGNAL_OK) {
        receipt->valid = 1;
        receipt->cue_backed = 1;
        receipt->track02_md5_verified = 1;
        receipt->mode1_2352 = 1;
        receipt->no_synthetic_cache = 1;
        m12_copy_string(receipt->cue_path, sizeof(receipt->cue_path),
                        status->theronMedia.cue_path);
        m12_copy_string(receipt->track02_path, sizeof(receipt->track02_path),
                        version->matchedPath);
        m12_copy_string(receipt->track02_md5, sizeof(receipt->track02_md5),
                        version->matchedMd5);
    }
    free(bytes);
}

static int m12_copy_file_to_path(const char* srcPath, const char* dstPath) {
    FILE* in;
    FILE* out;
    unsigned char buffer[8192];
    size_t n;
    struct stat sourceStatus;
    struct stat destinationStatus;
    if (!srcPath || !dstPath || m12_path_is_virtual_asset(srcPath)) {
        return 0;
    }
    /* A selected version may already be materialized below asset-cache and
     * then be scanned again as the user's data root.  Opening dstPath with
     * "wb" after opening the identical source truncates the authenticated
     * game file before its copy can start.  The cache is a view of the
     * original package, so an exact same-path request is already complete;
     * leave the bytes untouched rather than turning a re-scan into data
     * loss. */
    if (strcmp(srcPath, dstPath) == 0) {
        return 1;
    }
    /* Cache materialization used to rewrite every source file on each start.
     * Preserve the source modification time after a successful copy and use
     * the same (size, mtime) invalidation key as the persistent scan cache.
     * This avoids re-copying a verified loose package while a changed source,
     * truncated cache member, or missing member still takes the full copy
     * path. The later package-specific hash gates remain the authority for
     * launch admission. */
    if (stat(srcPath, &sourceStatus) == 0 &&
        stat(dstPath, &destinationStatus) == 0 &&
        sourceStatus.st_size == destinationStatus.st_size &&
        sourceStatus.st_mtime == destinationStatus.st_mtime) {
        return 1;
    }
    in = fopen(srcPath, "rb");
    if (!in) {
        return 0;
    }
    out = fopen(dstPath, "wb");
    if (!out) {
        fclose(in);
        return 0;
    }
    while ((n = fread(buffer, 1U, sizeof(buffer), in)) > 0U) {
        if (fwrite(buffer, 1U, n, out) != n) {
            fclose(in);
            fclose(out);
            return 0;
        }
    }
    if (ferror(in)) {
        fclose(in);
        fclose(out);
        return 0;
    }
    fclose(in);
    if (fclose(out) != 0) {
        return 0;
    }
#ifdef _WIN32
    {
        struct _utimbuf times;
        times.actime = sourceStatus.st_atime;
        times.modtime = sourceStatus.st_mtime;
        (void)_utime(dstPath, &times);
    }
#else
    {
        struct utimbuf times;
        times.actime = sourceStatus.st_atime;
        times.modtime = sourceStatus.st_mtime;
        (void)utime(dstPath, &times);
    }
#endif
    return 1;
}

static int m12_game_uses_flat_dat_runtime(const char* gameId) {
    return gameId &&
           (strcmp(gameId, "dm1") == 0 ||
            strcmp(gameId, "csb") == 0 ||
            strcmp(gameId, "dm2") == 0 ||
            strcmp(gameId, "theron") == 0);
}

static const char* m12_required_runtime_cache_leaf(
    const char* gameId,
    const M12_AssetRequiredFileStatus* fileStatus) {
    if (gameId && fileStatus && fileStatus->roleId &&
        strcmp(gameId, "theron") == 0 &&
        strcmp(fileStatus->roleId, "track02") == 0) {
        return "track02.bin";
    }
    return fileStatus ? fileStatus->label : NULL;
}

static int m12_materialize_required_file(const M12_AssetRequiredFileStatus* fileStatus,
                                         const char* outPath) {
    if (!fileStatus || !outPath || !fileStatus->matched) {
        return 0;
    }
    if (m12_path_is_virtual_asset(fileStatus->matchedPath)) {
        return asset_extract_virtual_path(fileStatus->matchedPath, outPath);
    }
    return m12_copy_file_to_path(fileStatus->matchedPath, outPath);
}

static int m12_copy_optional_ordinary_if_present(const char* candidate,
                                                 const char* outPath) {
    FILE* fp;
    if (!candidate || !outPath || candidate[0] == '\0' ||
        m12_path_is_virtual_asset(candidate)) {
        return 0;
    }
    fp = fopen(candidate, "rb");
    if (!fp) {
        return 0;
    }
    fclose(fp);
    return m12_copy_file_to_path(candidate, outPath);
}

static int m12_materialize_optional_virtual_sibling(const char* seedVirtualPath,
                                                   const char* entryDir,
                                                   const char* label,
                                                   const char* outPath) {
    const char* sep;
    char candidate[M12_ASSET_DATA_DIR_CAPACITY];
    size_t prefixLen;
    int rc;
    if (!seedVirtualPath || !entryDir || !label || !outPath ||
        !m12_path_is_virtual_asset(seedVirtualPath)) {
        return 0;
    }
    sep = strstr(seedVirtualPath, "::");
    /* ADF-in-archive paths are archive::disk.adf::FILE.  Optional source
     * siblings belong beside FILE inside the disk, so retain every outer
     * container segment and replace only the final entry component. */
    while (sep) {
        const char* next = strstr(sep + 2, "::");
        if (!next) {
            break;
        }
        sep = next;
    }
    if (!sep) {
        return 0;
    }
    prefixLen = (size_t)(sep - seedVirtualPath) + 2U;
    rc = entryDir[0] != '\0'
             ? snprintf(candidate, sizeof(candidate), "%.*s%s/%s",
                        (int)prefixLen, seedVirtualPath, entryDir, label)
             : snprintf(candidate, sizeof(candidate), "%.*s%s",
                        (int)prefixLen, seedVirtualPath, label);
    if (rc <= 0 || (size_t)rc >= sizeof(candidate)) {
        return 0;
    }
    /* 7zz accepts a missing member as a successful, zero-byte stdout
     * stream.  Optional DM1 startup files are non-empty source media, so a
     * zero-byte extraction must not stop the parent-directory search (for
     * example GRAPHICS.DAT lives in DATA/, while TITLE and SWOOSH live one
     * level above it in the original DOS archive). */
    if (!asset_extract_virtual_path(candidate, outPath)) {
        return 0;
    }
    {
        FILE* extracted = fopen(outPath, "rb");
        long length = 0L;
        if (!extracted || fseek(extracted, 0L, SEEK_END) != 0 ||
            (length = ftell(extracted)) <= 0L) {
            if (extracted) fclose(extracted);
            (void)remove(outPath);
            return 0;
        }
        fclose(extracted);
    }
    return 1;
}

static int m12_materialize_optional_for_cache_seed(const char* seedPath,
                                                   const char* label,
                                                   const char* outPath) {
    char parent[M12_ASSET_DATA_DIR_CAPACITY];
    char grandparent[M12_ASSET_DATA_DIR_CAPACITY];
    char candidate[M12_ASSET_DATA_DIR_CAPACITY];
    if (!seedPath || !label || !outPath || seedPath[0] == '\0') {
        return 0;
    }
    if (m12_path_is_virtual_asset(seedPath)) {
        const char* sep = strstr(seedPath, "::");
        const char* entry = sep ? sep + 2 : NULL;
        char entryDir[M12_ASSET_DATA_DIR_CAPACITY];
        char entryParent[M12_ASSET_DATA_DIR_CAPACITY];
        char* slash;
        if (!entry || entry[0] == '\0') {
            return 0;
        }
        /* A nested disk image is represented as
         * archive.7z::disk.msa::GRAPHICS.DAT.  The outer segments already
         * remain in m12_materialize_optional_virtual_sibling(); derive the
         * sibling directory from only the final disk member.  Keeping the
         * complete tail here would form archive.7z::disk.msa::disk.msa::
         * DUNGEON.DAT and silently make a selected Atari package lose its
         * paired dungeon after an otherwise successful broad-root scan. */
        while ((sep = strstr(entry, "::")) != NULL) {
            entry = sep + 2;
        }
        m12_copy_string(entryDir, sizeof(entryDir), entry);
        slash = strrchr(entryDir, '/');
        if (!slash) {
            slash = strrchr(entryDir, '\\');
        }
        if (slash) {
            *slash = '\0';
            if (m12_materialize_optional_virtual_sibling(seedPath,
                                                        entryDir,
                                                        label,
                                                        outPath)) {
                return 1;
            }
            m12_copy_string(entryParent, sizeof(entryParent), entryDir);
            slash = strrchr(entryParent, '/');
            if (!slash) {
                slash = strrchr(entryParent, '\\');
            }
            if (slash) {
                *slash = '\0';
                if (m12_materialize_optional_virtual_sibling(seedPath,
                                                            entryParent,
                                                            label,
                                                            outPath)) {
                    return 1;
                }
            }
        }
        return m12_materialize_optional_virtual_sibling(seedPath, "", label, outPath);
    }
    if (FSP_ParentDir(parent, sizeof(parent), seedPath)) {
        if (FSP_JoinPath(candidate, sizeof(candidate), parent, label) &&
            m12_copy_optional_ordinary_if_present(candidate, outPath)) {
            return 1;
        }
        if (FSP_ParentDir(grandparent, sizeof(grandparent), parent) &&
            FSP_JoinPath(candidate, sizeof(candidate), grandparent, label) &&
            m12_copy_optional_ordinary_if_present(candidate, outPath)) {
            return 1;
        }
    }
    return 0;
}

static void m12_materialize_dm1_startup_optional_cache(const char* seedPath,
                                                       const char* gameCacheDir) {
    static const char* const labels[] = {
        "TITLE", "TITLE.DAT", "SWOOSH", "SWOOSH.DAT"
    };
    size_t i;
    if (!seedPath || !gameCacheDir || seedPath[0] == '\0' ||
        gameCacheDir[0] == '\0') {
        return;
    }
    for (i = 0U; i < sizeof(labels) / sizeof(labels[0]); ++i) {
        char outPath[M12_ASSET_DATA_DIR_CAPACITY];
        if (!FSP_JoinPath(outPath, sizeof(outPath), gameCacheDir, labels[i])) {
            continue;
        }
        (void)m12_materialize_optional_for_cache_seed(seedPath,
                                                      labels[i],
                                                      outPath);
    }
}

/* The four Amiga presentation sidecars are executable/animation media, not
 * filename conventions.  Greatstone's Amiga 3.1 catalogue identifies their
 * roles, while the fingerprint registry records the accepted original bytes.
 * Never place a name-matched archive member in the runtime cache: that would
 * let a synthetic TITL/ENDA/KAOS/SWSH file impersonate source media. */
static int m12_csb_amiga_sidecar_label_known(const char* label) {
    static const char* const labels[] = {
        "TITL.DAT", "ENDA.DAT", "KAOS.FTL", "SWSH.FTL", "ANIM.FTL",
        "APPA.FTL", "APPB.FTL", "BJELoad_R", "CNFG.FTL", "GRF1.FTL",
        "MEM1.FTL", "USIO.FTL", "VDEO.FTL", NULL
    };
    size_t index;
    if (!label) return 0;
    for (index = 0U; labels[index] != NULL; ++index) {
        if (strcmp(label, labels[index]) == 0) return 1;
    }
    return 0;
}

static const char* m12_csb_amiga_sidecar_expected_md5(const char* versionId,
                                                       const char* label) {
    if (!versionId || !label) {
        return NULL;
    }
    /* ReDMCSB COMPILE.H:274-298 distinguishes A35E's direct APPB C03_GAME
     * program from A35M's KAOS/ANIM/APPB family.  These values are MD5s of
     * the supplied original 3.5 ADFs, not names copied out of an archive. */
    if (strcmp(versionId, "amiga35-en") == 0) {
        if (strcmp(label, "ANIM.FTL") == 0) return "60ffbbe31830f2fe262cb8dee862b7fc";
        if (strcmp(label, "APPA.FTL") == 0) return "8d68df400f71672df4d0339c806c6a25";
        if (strcmp(label, "APPB.FTL") == 0) return "11d8d059cd8f241d6f68ec09c5c8b66d";
        if (strcmp(label, "BJELoad_R") == 0) return "6aec320606f014a149548e664719cf5b";
        if (strcmp(label, "CNFG.FTL") == 0) return "00dae1fcfe37b5bcb3ef1c59c9c0afca";
        if (strcmp(label, "ENDA.DAT") == 0) return "9f2b73ff73ad0032810d79021c900ca9";
        if (strcmp(label, "GRF1.FTL") == 0) return "03d188f89640683b76f4b502415c7dee";
        if (strcmp(label, "MEM1.FTL") == 0) return "383bd296e025a1eb2ee941cf5eb6ee29";
        if (strcmp(label, "SWSH.FTL") == 0) return "ff3872baaed8ee4e83ee3c0684b2eeec";
        if (strcmp(label, "USIO.FTL") == 0) return "65a18a7d553186df1206241abbd1560e";
        if (strcmp(label, "VDEO.FTL") == 0) return "d86f045085481448f6ae3db8d3d640d2";
        return NULL;
    }
    if (strcmp(versionId, "amiga35-multi") == 0) {
        if (strcmp(label, "TITL.DAT") == 0) return "5b590ea3a6f5eed513b5678b01468ee4";
        if (strcmp(label, "ENDA.DAT") == 0) return "9f2b73ff73ad0032810d79021c900ca9";
        if (strcmp(label, "KAOS.FTL") == 0) return "229d3253968d6e616f8b5171efdf04a5";
        if (strcmp(label, "SWSH.FTL") == 0) return "ff3872baaed8ee4e83ee3c0684b2eeec";
        if (strcmp(label, "ANIM.FTL") == 0) return "0685af41f4ec2d941eb6450d0f331b2c";
        if (strcmp(label, "APPA.FTL") == 0) return "8d68df400f71672df4d0339c806c6a25";
        if (strcmp(label, "APPB.FTL") == 0) return "1533410beaeea4fa614ae0f0142e0861";
        if (strcmp(label, "BJELoad_R") == 0) return "758e8549f2280e44ebeae2ae4790d644";
        if (strcmp(label, "CNFG.FTL") == 0) return "00dae1fcfe37b5bcb3ef1c59c9c0afca";
        if (strcmp(label, "GRF1.FTL") == 0) return "03d188f89640683b76f4b502415c7dee";
        if (strcmp(label, "MEM1.FTL") == 0) return "383bd296e025a1eb2ee941cf5eb6ee29";
        if (strcmp(label, "USIO.FTL") == 0) return "65a18a7d553186df1206241abbd1560e";
        if (strcmp(label, "VDEO.FTL") == 0) return "d86f045085481448f6ae3db8d3d640d2";
        return NULL;
    }
    /* ReDMCSB COMPILE.H:199-243 assigns A31E APPB.FTL directly to C03_GAME
     * and BJELoad_R to C02.  These are the original English-only A31E disk
     * members (not the similarly named A31M programs). */
    if (strcmp(versionId, "amiga31-en") == 0) {
        if (strcmp(label, "ANIM.FTL") == 0) return "60ffbbe31830f2fe262cb8dee862b7fc";
        if (strcmp(label, "APPA.FTL") == 0) return "50f9e544dc59e400f53cb6f6b63d3bc5";
        if (strcmp(label, "APPB.FTL") == 0) return "af50ff33c61c22e20784d74266d81d1e";
        if (strcmp(label, "BJELoad_R") == 0) return "2788ef63f246b4d3c74c64dff9dcdbde";
        if (strcmp(label, "CNFG.FTL") == 0) return "00dae1fcfe37b5bcb3ef1c59c9c0afca";
        if (strcmp(label, "ENDA.DAT") == 0) return "9f2b73ff73ad0032810d79021c900ca9";
        if (strcmp(label, "GRF1.FTL") == 0) return "b6991c6c24ae458261c2ae697e0f0972";
        if (strcmp(label, "MEM1.FTL") == 0) return "383bd296e025a1eb2ee941cf5eb6ee29";
        if (strcmp(label, "SWSH.FTL") == 0) return "ff3872baaed8ee4e83ee3c0684b2eeec";
        if (strcmp(label, "USIO.FTL") == 0) return "a2d74b774e850e6153fa8413bc82372b";
        if (strcmp(label, "VDEO.FTL") == 0) return "eaee4e768a1ecac7ecb8e350fd697142";
        return NULL;
    }
    if (strcmp(versionId, "amiga31-multi") != 0) {
        return NULL;
    }
    if (strcmp(label, "TITL.DAT") == 0) return "5b590ea3a6f5eed513b5678b01468ee4";
    if (strcmp(label, "ENDA.DAT") == 0) return "9f2b73ff73ad0032810d79021c900ca9";
    if (strcmp(label, "KAOS.FTL") == 0) return "dbb79832c9cc3db82886ba8d3f72748a";
    if (strcmp(label, "SWSH.FTL") == 0) return "ff3872baaed8ee4e83ee3c0684b2eeec";
    /* Original A31M/A33M program receipt, read from the same ADF as TITL.DAT.
     * ReDMCSB COMPILE.H:246-272 maps APPB to C08_LANG and each version's
     * KAOS to C03_GAME; APPA.C:51-81 owns the APPA -> ANIM -> APPB handoff. */
    if (strcmp(label, "ANIM.FTL") == 0) return "60ffbbe31830f2fe262cb8dee862b7fc";
    if (strcmp(label, "APPA.FTL") == 0) return "8d68df400f71672df4d0339c806c6a25";
    if (strcmp(label, "APPB.FTL") == 0) return "35987d3f0278c6036fcc24786d4a75d7";
    if (strcmp(label, "BJELoad_R") == 0) return "758e8549f2280e44ebeae2ae4790d644";
    if (strcmp(label, "CNFG.FTL") == 0) return "00dae1fcfe37b5bcb3ef1c59c9c0afca";
    if (strcmp(label, "GRF1.FTL") == 0) return "03d188f89640683b76f4b502415c7dee";
    if (strcmp(label, "MEM1.FTL") == 0) return "383bd296e025a1eb2ee941cf5eb6ee29";
    if (strcmp(label, "USIO.FTL") == 0) return "65a18a7d553186df1206241abbd1560e";
    if (strcmp(label, "VDEO.FTL") == 0) return "a237ff4ba7523f9a02cb992d60056fc8";
    return NULL;
}

static int m12_csb_amiga_sidecar_md5_matches(const char* versionId,
                                              const char* label,
                                              const char* actualMd5) {
    const char* expectedMd5 = m12_csb_amiga_sidecar_expected_md5(versionId,
                                                                  label);
    if (expectedMd5 && actualMd5 && strcmp(actualMd5, expectedMd5) == 0) {
        return 1;
    }
    /* The authenticated A33M ADF shares A31M's graphics/title identity but
     * carries its own original C03_GAME binary. Keep this alternate digest
     * constrained to KAOS.FTL in that same admitted package family. */
    return versionId && label && actualMd5 &&
           strcmp(versionId, "amiga31-multi") == 0 &&
           strcmp(label, "KAOS.FTL") == 0 &&
           strcmp(actualMd5, "dc2f97e177843046a969ebc2d7b74778") == 0;
}

#if defined(FIRESTAFF_DEVELOPMENT_MEDIA_EXTRACTION)
static int m12_csb_amiga_a31e_program_receipt_ready(const char* gameCacheDir) {
    static const struct {
        const char* name;
        const char* md5;
    } programs[] = {
        { "APPB.FTL", "af50ff33c61c22e20784d74266d81d1e" },
        { "BJELoad_R", "2788ef63f246b4d3c74c64dff9dcdbde" }
    };
    size_t i;
    char path[M12_ASSET_DATA_DIR_CAPACITY];
    char md5[M12_ASSET_MD5_CAPACITY];
    if (!gameCacheDir || !gameCacheDir[0]) return 0;
    for (i = 0U; i < sizeof(programs) / sizeof(programs[0]); ++i) {
        if (!FSP_JoinPath(path, sizeof(path), gameCacheDir, programs[i].name) ||
            !m12_file_md5_hex(path, md5) || strcmp(md5, programs[i].md5) != 0) {
            return 0;
        }
    }
    return 1;
}
#endif

static int m12_materialize_authenticated_csb_amiga_sidecar(
    const char* seedPath, const char* versionId, const char* label,
    const char* outPath) {
    const char* expectedMd5 = m12_csb_amiga_sidecar_expected_md5(versionId,
                                                                   label);
    char md5[M12_ASSET_MD5_CAPACITY];
    if (!expectedMd5 ||
        !m12_materialize_optional_for_cache_seed(seedPath, label, outPath)) {
        return 0;
    }
    if (!m12_file_md5_hex(outPath, md5) ||
        !m12_csb_amiga_sidecar_md5_matches(versionId, label, md5)) {
        (void)remove(outPath);
        return 0;
    }
    return 1;
}

/* These Atari ST utility/startup files are executable or save-bearing source
 * media.  ReDMCSB ANIM.C, HINTLOAD.C and SWITCH.C open them by their original
 * roles, not merely by filename.  Keep the cache boundary hash-locked so an
 * incomplete external-archive extraction, a stale cache entry, or a loose
 * same-name file cannot impersonate the original package. */
static const char* m12_csb_atari_sidecar_expected_md5(const char* label) {
    if (!label) {
        return NULL;
    }
    if (strcmp(label, "HCSB.HTC") == 0) return "8ce69b54cf255a15e98e909bb45b9742";
    if (strcmp(label, "HCSB.DAT") == 0) return "708e113c869ab922633e885aa72a3c77";
    if (strcmp(label, "HINT.FTL") == 0) return "67007e7943f9ef6f0b12ff4bd1bef3d1";
    if (strcmp(label, "ANIMATE.DAT") == 0) return "9f8feb269c959c9fe722ac08f99d9c35";
    if (strcmp(label, "ANIMATE.SCR") == 0) return "4174d6de5384323072b185640ed31723";
    if (strcmp(label, "ANIMATE.FTL") == 0) return "e7dedcff055c069e22d083b8015b48e0";
    if (strcmp(label, "CHAOS.FTL") == 0) return "b170b74cfcca429dd54b07bbdc795484";
    if (strcmp(label, "FTLCODE") == 0) return "18abdf771f37e8953bf95ba2f462469d";
    if (strcmp(label, "SWITCH.DAT") == 0) return "b1fc60f2c0d8f8a89e5d4f295e93ae42";
    if (strcmp(label, "MINI.DAT") == 0) return "531ea104a2fbc2011ea73d11f274c57d";
    return NULL;
}

static int m12_materialize_authenticated_csb_atari_sidecar(
    const char* seedPath, const char* label, const char* outPath) {
    const char* expectedMd5 = m12_csb_atari_sidecar_expected_md5(label);
    char md5[M12_ASSET_MD5_CAPACITY];
    char sourcePath[M12_ASSET_DATA_DIR_CAPACITY];
    char container[M12_ASSET_DATA_DIR_CAPACITY];
    const char* sep;
    int copied = 0;
    if (!expectedMd5) {
        return 0;
    }
    copied = m12_materialize_optional_for_cache_seed(seedPath, label, outPath);
    if (copied && m12_file_md5_hex(outPath, md5) &&
        strcmp(md5, expectedMd5) == 0) {
        return 1;
    }
    /* The filename sibling is merely a convenience.  A 7z/RAR extraction
     * that yields different bytes must be retried through the exact selected
     * container's registered MD5, never accepted as an optional fallback.
     * ReDMCSB ANIM.C/HINTLOAD.C/SWITCH.C load executable/save-bearing media,
     * so a same-name sibling is not interchangeable source data. */
    (void)remove(outPath);
    sep = seedPath ? strstr(seedPath, "::") : NULL;
    if (sep) {
        size_t length = (size_t)(sep - seedPath);
        if (length == 0U || length >= sizeof(container)) {
            return 0;
        }
        memcpy(container, seedPath, length);
        container[length] = '\0';
    } else if (!FSP_ParentDir(container, sizeof(container), seedPath)) {
        return 0;
    }
    if (!asset_find_by_md5(container, expectedMd5, sourcePath,
                           (int)sizeof(sourcePath), 32) ||
        !(m12_path_is_virtual_asset(sourcePath)
              ? asset_extract_virtual_path(sourcePath, outPath)
              : m12_copy_file_to_path(sourcePath, outPath)) ||
        !m12_file_md5_hex(outPath, md5) || strcmp(md5, expectedMd5) != 0) {
        (void)remove(outPath);
        return 0;
    }
    return 1;
}

static void m12_materialize_csb_startup_optional_cache(const char* seedPath,
                                                       const char* gameCacheDir,
                                                       const char* amigaVersionId,
                                                       int permitAtariStSidecars) {
    static const char* const labels[] = {
        "SWOOSH", "SWOOSH.DAT",
        /* PC3.4 SWSHSND.C G0746 raw startup sample. Keep every accepted
         * source filename beside GRAPHICS.DAT when a verified package was
         * found inside an archive; CSB_V1_BootProfile reads these ordinary
         * cache paths and refuses any wrong-size substitute. */
        "SWSHSND.C", "SWSHSND.DAT", "SWSH.SND", "SWSHSDAT.BIN",
        "SWSHSDAT.DAT",
        "DUNGEONB.DAT", "HCSB.HTC", "HCSBF.HTC", "HCSBG.HTC",
        /* ReDMCSB: HINTLOAD.C lines 15-18 names HCSB.HTC, HCSB.DAT and
         * CSBGAME.DAT as one Hint/Oracle media family.  HINTTEXT.C line 28
         * reads graphic 0 from HCSB.DAT, so preserve it when the verified
         * GRAPHICS.DAT anchor came from an archive.  The remaining files are
         * original Utility Disk companions: HINT.FTL starts the tool,
         * ANIM.C line 67 loads ANIMATE.DAT/SCR, and SWITCH.C line 473 loads
         * SWITCH.DAT.  They are optional and never affect the launch gate. */
        "HCSB.DAT", "HINT.FTL", "ANIMATE.DAT", "ANIMATE.SCR", "ANIMATE.FTL",
        "CHAOS.FTL", "FTLCODE", "SWITCH.DAT",
        /* Greatstone's Amiga 3.1 EN/FR/GE catalog distinguishes the
         * title-animation bank from the PC C001 route: TITL.DAT contains
         * its AN/PL/EN/DL sequence, ENDA.DAT carries the end animation, and
         * KAOS.FTL/SWSH.FTL supply their source palettes and FTL logo media.
         * Keep these exact package sidecars beside the selected Amiga
         * GRAPHICS.DAT so a later Amiga presenter cannot fall back to the
         * incompatible PC title assets. */
        "TITL.DAT", "ENDA.DAT", "KAOS.FTL", "SWSH.FTL",
        /* ReDMCSB COMPILE.H:199-243 and APPA.C:51-68 describe the native
         * A31 application handoff.  These are the original executable and
         * library members that own the Amiga title route; retain them from
         * the same verified ADF receipt for byte inventory and a future
         * native handoff.  They are deliberately not executable fallbacks:
         * M11 still refuses the route until every member is fingerprinted
         * and its program contract is implemented. */
        "ANIM.FTL", "APPA.FTL", "APPB.FTL", "BJELoad_R", "CNFG.FTL",
        "GRAPH21.BIN", "GRAPH676.BIN", "GRF1.FTL", "MEM1.FTL",
        "USIO.FTL", "VDEO.FTL",
        /* The Victor FM Towns CD keeps its presentation media at the ISO
         * root, beside CDATA/CJDATA rather than beside GRAPHICS.DAT.  Keep
         * the original ANM streams in the materialized package so the FM
         * Towns presenter can consume its own title, story and ending data
         * instead of borrowing a PC/Amiga startup sequence.  They remain
         * optional: only the hash-verified graphics/dungeon pair admits
         * launch.  See Greatstone's FM Towns file inventory and the local
         * CD parser's TITLE.ANM/STORY.ANM/ENDING.ANM catalogue. */
        "TITLE.ANM", "STORY.ANM", "ENDING.ANM",
        /* The language-specific FM Towns programs are P3 (Phar Lap 386)
         * executables.  Preserve both original files from the same Victor
         * package as the ANM streams: this keeps launch/capture provenance
         * intact and prevents a future FM Towns handoff from borrowing a
         * PC, Amiga, or synthetic program image. */
        "CHTWE.EXP", "CHTWJ.EXP",
        /* The same CD's 24 original champion records are individual CMP
         * files under PORTRAIT/.  Preserve their directory in the cache:
         * the FM Towns decoder reads the embedded name/title and 4bpp pixels,
         * so a generic PC portrait or a generated face is not an equivalent
         * substitute.  The names are the ISO9660 inventory from the retail
         * Victor disc (also catalogued by Greatstone). */
        "PORTRAIT/ALEX.CMP", "PORTRAIT/AZIZI.CMP", "PORTRAIT/BORIS.CMP",
        "PORTRAIT/CHANI.CMP", "PORTRAIT/DAROOU.CMP", "PORTRAIT/ELIJA.CMP",
        "PORTRAIT/GANDO.CMP", "PORTRAIT/GOTHMOG.CMP", "PORTRAIT/HALK.CMP",
        "PORTRAIT/HAWK.CMP", "PORTRAIT/HISSSSA.CMP", "PORTRAIT/IAIDO.CMP",
        "PORTRAIT/LEIF.CMP", "PORTRAIT/LEYLA.CMP", "PORTRAIT/LINFLAS.CMP",
        "PORTRAIT/MOPHUS.CMP", "PORTRAIT/NABI.CMP", "PORTRAIT/SONJA.CMP",
        "PORTRAIT/STAMM.CMP", "PORTRAIT/SYRA.CMP", "PORTRAIT/TIGGY.CMP",
        "PORTRAIT/WUTSE.CMP", "PORTRAIT/WUUF.CMP", "PORTRAIT/ZED.CMP",
        /* DMWeb Saved Game Files: MINI.DAT is the original Atari ST/Amiga
         * CSB campaign save; the Amiga multilingual Utility Disk instead
         * carries its French and German campaigns as MINIF.DAT / MINIG.DAT.
         * Keep every original campaign member with an archive-backed
         * installation so Resume can hand its authenticated GAMEBLOCK
         * payload to the native CSB runtime. */
        "MINI.DAT", "MINIF.DAT", "MINIG.DAT",
        "CSBGAME.DAT", "CSBGAME1.DAT", "CSBGAME2.DAT",
        "CSBGAME3.DAT", "CSBGAME4.DAT", "CSB.DAT", "CSBGRAPH.DAT",
        /* CSBWin/CSBGraffer spells this optional override
         * CSBgraphics.dat. Preserve that exact on-disk spelling as well as
         * the short CSBGRAPH.DAT legacy name, so a hash-admitted override
         * inside a user archive reaches the existing real-data scanner. */
        "CSBgraphics.dat"
    };
    size_t i;
    if (!seedPath || !gameCacheDir || seedPath[0] == '\0' ||
        gameCacheDir[0] == '\0') {
        return;
    }
    for (i = 0U; i < sizeof(labels) / sizeof(labels[0]); ++i) {
        char outPath[M12_ASSET_DATA_DIR_CAPACITY];
        char outParent[M12_ASSET_DATA_DIR_CAPACITY];
        const char* amigaExpectedMd5;
        const char* atariExpectedMd5;
        if (!FSP_JoinPath(outPath, sizeof(outPath), gameCacheDir, labels[i])) {
            continue;
        }
        /* The PORTRAIT directory's CMP files keep a source-owned relative
         * path, not a flattened
         * filename.  Create its cache parent before extracting from an ISO,
         * ZIP or nested ADF container. */
        if (!FSP_ParentDir(outParent, sizeof(outParent), outPath) ||
            !FSP_CreateDirectoryRecursive(outParent)) {
            continue;
        }
        /* PC34 and A31E share a GRAPHICS.DAT fingerprint, but not a title
         * route.  An outer archive can contain both editions, so an
         * authenticated TITL.DAT is still not sufficient evidence to attach
         * it to whichever graphics member the scanner selected.  Only the
         * paired A31E version admission may retain these four sidecars.
         * ReDMCSB APPA.C:51-53 selects the Amiga FTL/TITL path, whereas
         * TITLE.C F0437 owns PC34's C001 sequence. */
        amigaExpectedMd5 = amigaVersionId
            ? m12_csb_amiga_sidecar_expected_md5(amigaVersionId, labels[i])
            : NULL;
        atariExpectedMd5 = m12_csb_atari_sidecar_expected_md5(labels[i]);
        if (m12_csb_amiga_sidecar_label_known(labels[i]) &&
            (!amigaVersionId || amigaExpectedMd5 == NULL)) {
            (void)remove(outPath);
            continue;
        }
        /* Do not turn filename-only Atari sidecars (including player save
         * names) into runtime data.  Each admissible Atari member above has
         * a byte identity in the source registry. */
        if (permitAtariStSidecars && atariExpectedMd5 == NULL) {
            (void)remove(outPath);
            continue;
        }
        if (!(amigaExpectedMd5 != NULL
                  ? m12_materialize_authenticated_csb_amiga_sidecar(
                        seedPath, amigaVersionId, labels[i], outPath)
                  : permitAtariStSidecars && atariExpectedMd5 != NULL
                    ? m12_materialize_authenticated_csb_atari_sidecar(
                        seedPath, labels[i], outPath)
                  : m12_materialize_optional_for_cache_seed(seedPath,
                                                            labels[i], outPath))) {
            /* The cache is a materialized view of this exact package, not a
             * sidecar store.  In particular, DMWeb's Saved Game Files
             * reference distinguishes MINI.DAT (the original CSB campaign
             * save) from a player-created CSBGAME.DAT.  If either member is
             * absent from the package currently selected by hash, a stale
             * cache file must not be offered as real resume data. */
            (void)remove(outPath);
        }
    }
}

static int m12_required_file_needs_runtime_cache(const M12_AssetStatus* status,
                                                 int gameIndex,
                                                 const M12_AssetRequiredFileStatus* fileStatus) {
    char directPath[M12_ASSET_DATA_DIR_CAPACITY];
    char gamePath[M12_ASSET_DATA_DIR_CAPACITY];
    char gameLeaf[M12_ASSET_DATA_DIR_CAPACITY];
    const char* gameId;
    const char* runtimeRoot;
    const char* cacheLeaf;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT ||
        !fileStatus || !fileStatus->matched || !fileStatus->label ||
        fileStatus->matchedPath[0] == '\0') {
        return 0;
    }
    gameId = g_games[gameIndex].gameId;
    cacheLeaf = m12_required_runtime_cache_leaf(gameId, fileStatus);
    if (!cacheLeaf || cacheLeaf[0] == '\0') {
        return 1;
    }
    if (m12_path_is_virtual_asset(fileStatus->matchedPath)) {
        return 1;
    }
    if (strcmp(gameId, "theron") == 0) {
        return 0;
    }
    if (!m12_path_tail_equals(fileStatus->matchedPath, cacheLeaf)) {
        return 1;
    }
    runtimeRoot = status->runtimeDataDirs[gameIndex][0] != '\0'
        ? status->runtimeDataDirs[gameIndex]
        : status->dataDir;
    if (!runtimeRoot || runtimeRoot[0] == '\0') {
        return 1;
    }
    if (FSP_JoinPath(directPath, sizeof(directPath),
                     runtimeRoot, cacheLeaf) &&
        m12_ascii_equals_ignore_case(directPath, fileStatus->matchedPath)) {
        return 0;
    }
    if (FSP_JoinPath(gamePath, sizeof(gamePath), runtimeRoot, gameId) &&
        FSP_JoinPath(gameLeaf, sizeof(gameLeaf), gamePath, cacheLeaf) &&
        m12_ascii_equals_ignore_case(gameLeaf, fileStatus->matchedPath)) {
        return 0;
    }
    return 1;
}

static int m12_search_root_already_added(
    const char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
    size_t count,
    const char* candidate) {
    size_t i;
    if (!candidate || candidate[0] == '\0') {
        return 1;
    }
    for (i = 0U; i < count; ++i) {
        if (m12_same_path(roots[i], candidate)) {
            return 1;
        }
    }
    return 0;
}

static void m12_add_unique_search_root(
    char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
    size_t* count,
    const char* candidate) {
    if (!roots || !count || !candidate || candidate[0] == '\0') {
        return;
    }
    if (m12_search_root_already_added(roots, *count, candidate)) {
#ifdef FIRESTAFF_ASSET_STATUS_TESTING
        g_m12ScanMetrics.duplicateRootSkips++;
#endif
        return;
    }
    if (*count >= M12_SEARCH_ROOT_COUNT) {
        return;
    }
    m12_copy_string(roots[*count], M12_ASSET_DATA_DIR_CAPACITY, candidate);
    ++(*count);
}

static size_t m12_build_search_roots(char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
                                     const char* requestedDataDir,
                                     char legacyFallbackDir[M12_ASSET_DATA_DIR_CAPACITY]) {
    char defaultOriginals[M12_ASSET_DATA_DIR_CAPACITY];
    char legacyData[M12_ASSET_DATA_DIR_CAPACITY];
    size_t count = 0U;

    legacyFallbackDir[0] = '\0';
    defaultOriginals[0] = '\0';
    legacyData[0] = '\0';

    if (requestedDataDir && requestedDataDir[0] != '\0') {
        /* Caller passed --data-dir (or equivalent) explicitly. Honor that:
         * use ONLY the requested directory as a search root. The default
         * fallbacks (~/.firestaff/data + friends) only apply on the menu/
         * launch path, which calls Scan with requestedDataDir == NULL. */
        m12_add_unique_search_root(roots, &count, requestedDataDir);
#ifdef FIRESTAFF_ASSET_STATUS_TESTING
        g_m12ScanMetrics.rootCount = count;
#endif
        return count;
    }

    if (FSP_ResolveDataDir(legacyData, sizeof(legacyData), NULL)) {
        m12_copy_string(legacyFallbackDir, M12_ASSET_DATA_DIR_CAPACITY, legacyData);
        m12_add_unique_search_root(roots, &count, legacyData);
    }
    if (FSP_GetDefaultOriginalsDir(defaultOriginals, sizeof(defaultOriginals))) {
        m12_add_unique_search_root(roots, &count, defaultOriginals);
    }
    if (count == 0U) {
        m12_add_unique_search_root(roots, &count, ".");
    }
#ifdef FIRESTAFF_ASSET_STATUS_TESTING
    g_m12ScanMetrics.rootCount = count;
#endif
    return count;
}


static int m12_root_has_original_candidate(
    const char* root,
    M12_ScanProgressContext* progressCtx,
    size_t totalChecks,
    size_t* checksDone) {
    char path[M12_ASSET_DATA_DIR_CAPACITY + 64];
    size_t i;
    int s;
    if (!root || root[0] == '\0') {
        return 0;
    }
    for (s = 0; g_assetCandidateSubdirs[s] != NULL; ++s) {
        char subroot[M12_ASSET_DATA_DIR_CAPACITY];
        if (g_assetCandidateSubdirs[s][0] == '\0') {
            m12_copy_string(subroot, sizeof(subroot), root);
        } else {
            snprintf(subroot, sizeof(subroot), "%s/%s", root, g_assetCandidateSubdirs[s]);
        }
        for (i = 0U; g_originalCandidateNames[i] != NULL; ++i) {
            FILE* fp;
            if (FSP_JoinPath(path, sizeof(path), subroot,
                             g_originalCandidateNames[i])) {
                fp = fopen(path, "rb");
                if (fp) {
                    fclose(fp);
                    if (!m12_scan_progress_set_step_percent(progressCtx, 100U)) {
                        return 0;
                    }
                    return 1;
                }
            }
            if (checksDone) {
                ++*checksDone;
                if (totalChecks > 0U &&
                    !m12_scan_progress_set_step_percent(
                        progressCtx,
                        (unsigned int)((*checksDone * 100U) / totalChecks))) {
                    return 0;
                }
            }
        }
    }
    return 0;
}

static int m12_promote_game_subdir_scan_root(
    const char* requestedDataDir,
    char promoted[M12_ASSET_DATA_DIR_CAPACITY]) {
    char parent[M12_ASSET_DATA_DIR_CAPACITY];
    const char* leaf;
    if (promoted) {
        promoted[0] = '\0';
    }
    if (!requestedDataDir || requestedDataDir[0] == '\0' || !promoted ||
        !FSP_DirExists(requestedDataDir)) {
        return 0;
    }
    leaf = m12_path_leaf(requestedDataDir);
    if (!m12_is_known_game_data_leaf(leaf) ||
        !FSP_ParentDir(parent, sizeof(parent), requestedDataDir) ||
        !FSP_DirExists(parent)) {
        return 0;
    }
    m12_copy_string(promoted, M12_ASSET_DATA_DIR_CAPACITY, parent);
    return promoted[0] != '\0';
}

static uint32_t m12_rd32_be_local(const uint8_t* p) {
    return ((uint32_t)p[0] << 24) |
           ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) |
           (uint32_t)p[3];
}

static int m12_read_file_bytes(const char* path,
                               unsigned char** outData,
                               size_t* outSize) {
    if (!path || !outData || !outSize) {
        return 0;
    }
    return asset_read_path_alloc(path, (uint8_t**)outData, outSize);
}

/* The generic path reader deliberately caps regular archive members at
 * 16 MiB.  An original F31 RAR instead stores its complete 507 MiB raw CD as
 * one member.  It reaches this reader only after the external extractor has
 * written it to Firestaff-owned staging and the CD parser has accepted it.
 * Keep a separate explicit ceiling so that this exception cannot become an
 * unbounded general-purpose file loader. */
#if defined(FIRESTAFF_DEVELOPMENT_MEDIA_EXTRACTION)
static int m12_read_csb_fmtowns_staged_image(const char* path,
                                             uint8_t** outData,
                                             size_t* outSize) {
    enum { M12_CSB_FMTOWNS_MAX_STAGED_IMAGE_BYTES = 768 * 1024 * 1024 };
    FILE* file;
    long size;
    uint8_t* bytes;
    if (!path || !outData || !outSize) return 0;
    *outData = NULL;
    *outSize = 0U;
    file = fopen(path, "rb");
    if (!file || fseek(file, 0L, SEEK_END) != 0 ||
        (size = ftell(file)) <= 0 ||
        (unsigned long)size > M12_CSB_FMTOWNS_MAX_STAGED_IMAGE_BYTES ||
        fseek(file, 0L, SEEK_SET) != 0) {
        if (file) fclose(file);
        return 0;
    }
    bytes = (uint8_t*)malloc((size_t)size);
    if (!bytes || fread(bytes, 1U, (size_t)size, file) != (size_t)size) {
        free(bytes);
        fclose(file);
        return 0;
    }
    if (fclose(file) != 0) {
        free(bytes);
        return 0;
    }
    *outData = bytes;
    *outSize = (size_t)size;
    return 1;
}
#endif

static int m12_find_nexus_menu_bpk(const char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
                                   size_t rootCount,
                                   char outPath[M12_ASSET_DATA_DIR_CAPACITY]) {
    size_t rootIndex;
    if (!outPath) {
        return 0;
    }
    outPath[0] = '\0';
    for (rootIndex = 0U; rootIndex < rootCount; ++rootIndex) {
        char nexusDir[M12_ASSET_DATA_DIR_CAPACITY];
        char path[M12_ASSET_DATA_DIR_CAPACITY];
        if (FSP_JoinPath(path, sizeof(path), roots[rootIndex], "MENU.BPK") &&
            FSP_FileExists(path)) {
            m12_copy_string(outPath, M12_ASSET_DATA_DIR_CAPACITY, path);
            return 1;
        }
        if (FSP_JoinPath(nexusDir, sizeof(nexusDir), roots[rootIndex], "nexus") &&
            FSP_JoinPath(path, sizeof(path), nexusDir, "MENU.BPK") &&
            FSP_FileExists(path)) {
            m12_copy_string(outPath, M12_ASSET_DATA_DIR_CAPACITY, path);
            return 1;
        }
    }
    return 0;
}

static void m12_refresh_nexus_bpk_trailer_metadata(
    M12_AssetStatus* status,
    const char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
    size_t rootCount) {
    M12_NexusBpkTrailerMetadata* meta;
    char path[M12_ASSET_DATA_DIR_CAPACITY];
    unsigned char* data = NULL;
    size_t dataSize = 0U;
    Nexus_V1_BpkArchiveInfo info;
    Nexus_V1_BpkModeDistribution dist;
    Nexus_V1_BpkEntryPrefix trailer;
    if (!status) {
        return;
    }
    meta = &status->nexusBpkTrailer;
    memset(meta, 0, sizeof(*meta));
    meta->probed = 1;

    if (!m12_find_nexus_menu_bpk(roots, rootCount, path)) {
        return;
    }
    meta->found = 1;
    m12_copy_string(meta->matchedPath, sizeof(meta->matchedPath), path);
    if (!m12_read_file_bytes(path, &data, &dataSize)) {
        return;
    }

    if (nexus_v1_bpk_archive_parse(data, dataSize, &info) == 0 &&
        nexus_v1_bpk_archive_mode_distribution(data, dataSize, &dist) == 0) {
        meta->parsed = 1;
        meta->entryCount = info.entry_count_hint;
        meta->prs3PayloadCount = info.prs3_payload_count;
        meta->rawPayloadCount = info.raw_payload_count;
        meta->trailerFound = dist.trailer_found;
        meta->trailerIndex = dist.trailer_index;
        meta->mode8bppCount = dist.mode_count[NEXUS_V1_BPK_MODE_8BPP];
        meta->mode16bppCount = dist.mode_count[NEXUS_V1_BPK_MODE_16BPP];
        meta->mode24bppCount = dist.mode_count[NEXUS_V1_BPK_MODE_24BPP];
        meta->mode32bppCount = dist.mode_count[NEXUS_V1_BPK_MODE_32BPP];
        meta->trailerModeCount = dist.mode_count[NEXUS_V1_BPK_MODE_TRAILER];
        if (dist.trailer_found &&
            nexus_v1_bpk_archive_get_entry_prefix(data, dataSize,
                                                  dist.trailer_index,
                                                  &trailer) == 0 &&
            trailer.prefix_complete) {
            meta->trailerFirstOffset = m12_rd32_be_local(trailer.raw + 0U);
            meta->trailerSecondOffset = m12_rd32_be_local(trailer.raw + 4U);
        }
    }
    free(data);
}

static int m12_scan_original_candidates(
    M12_AssetStatus* status,
    const char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
    size_t rootCount,
    M12_ScanProgressContext* progressCtx) {
    size_t rootIndex;
    size_t subdirCount = 0U;
    size_t candidateCount = 0U;
    size_t totalChecks;
    size_t checksDone = 0U;
    if (!status) {
        return 0;
    }
    while (g_assetCandidateSubdirs[subdirCount] != NULL) ++subdirCount;
    while (g_originalCandidateNames[candidateCount] != NULL) ++candidateCount;
    totalChecks = rootCount * subdirCount * candidateCount;
    for (rootIndex = 0U; rootIndex < rootCount; ++rootIndex) {
        if (!m12_scan_progress_update(progressCtx,
                                      "checking original file candidates",
                                      NULL,
                                      roots[rootIndex],
                                      0)) {
            return 0;
        }
        if (m12_root_has_original_candidate(roots[rootIndex], progressCtx,
                                            totalChecks, &checksDone)) {
            status->originalFileCandidateFound = 1;
            return 1;
        }
        if (status->scanProgress.cancelled ||
            status->scanProgress.cancelRequested) {
            return 0;
        }
    }
    return m12_scan_progress_set_step_percent(progressCtx, 100U);
}

static const char* m12_effective_version_md5(const M12_VersionSpec* spec) {
#ifdef FIRESTAFF_ASSET_STATUS_TESTING
    if (spec && strcmp(spec->gameId, "dm1") == 0 &&
        strcmp(spec->versionId, "pc34-en") == 0 &&
        g_m12TestDm1Pc34EnglishGraphicsMd5[0] != '\0') {
        return g_m12TestDm1Pc34EnglishGraphicsMd5;
    }
    if (spec && strcmp(spec->gameId, "dm1") == 0 &&
        strcmp(spec->versionId, "pc34-multi") == 0 &&
        g_m12TestDm1MultiGraphicsMd5[0] != '\0') {
        return g_m12TestDm1MultiGraphicsMd5;
    }
    if (spec && strcmp(spec->gameId, "csb") == 0 &&
        strcmp(spec->versionId, "amiga31-en") == 0 &&
        g_m12TestCsbGraphicsMd5[0] != '\0') {
        return g_m12TestCsbGraphicsMd5;
    }
    if (spec && strcmp(spec->gameId, "csb") == 0 &&
        strcmp(spec->versionId, "pc34-en") == 0 &&
        g_m12TestCsbPc34GraphicsMd5[0] != '\0') {
        return g_m12TestCsbPc34GraphicsMd5;
    }
    if (spec && strcmp(spec->gameId, "dm2") == 0 &&
        strcmp(spec->versionId, "pc-en") == 0 &&
        g_m12TestDm2GraphicsMd5[0] != '\0') {
        return g_m12TestDm2GraphicsMd5;
    }
    if (spec && strcmp(spec->gameId, "dm2") == 0 &&
        strcmp(spec->versionId, "pc98-ja-demo") == 0 &&
        g_m12TestDm2Pc98DemoGraphicsMd5[0] != '\0') {
        return g_m12TestDm2Pc98DemoGraphicsMd5;
    }
    if (spec && strcmp(spec->gameId, "nexus") == 0 &&
        strcmp(spec->versionId, "nexus-saturn-jp") == 0 &&
        g_m12TestNexusDataMd5[0] != '\0') {
        return g_m12TestNexusDataMd5;
    }
    if (spec && strcmp(spec->gameId, "theron") == 0 &&
        strcmp(spec->versionId, "pce-jp") == 0 &&
        g_m12TestTheronTrack02Md5[0] != '\0') {
        return g_m12TestTheronTrack02Md5;
    }
#endif
    return spec ? spec->md5 : NULL;
}

/* French PC 3.4 EUDATA carries the shared multilingual game data but omits
 * the FTL startup logo. Admit this edition only when the authentic PC 3.4
 * English companion is discoverable in the same scanned source tree. The
 * standalone English edition remains launchable without this optional logo. */
static int m12_dm1_pc34_multi_has_startup_media(
    const char* matchedMediaPath) {
    static const char* const pc34SwooshMd5s[] = {
        "a66b607f3850e604b6703e90bbfb5189",
        NULL
    };
    char sourcePath[M12_ASSET_DATA_DIR_CAPACITY];
    char searchRoot[M12_ASSET_DATA_DIR_CAPACITY];
    char matchedPath[ASSET_PATH_MAX];
    char* memberSeparator;
    int matchIndex = -1;
    if (!matchedMediaPath || !matchedMediaPath[0]) return 0;
    m12_copy_string(sourcePath, sizeof(sourcePath), matchedMediaPath);
    memberSeparator = strstr(sourcePath, "::");
    if (memberSeparator) *memberSeparator = '\0';
    if (!FSP_FileExists(sourcePath) || FSP_DirExists(sourcePath) ||
        !FSP_ParentDir(searchRoot, sizeof(searchRoot), sourcePath)) {
        return 0;
    }
    if (!memberSeparator) {
        const char* leaf = strrchr(searchRoot, '/');
        const char* backslash = strrchr(searchRoot, '\\');
        char installRoot[M12_ASSET_DATA_DIR_CAPACITY];
        if (!leaf || (backslash && backslash > leaf)) leaf = backslash;
        leaf = leaf ? leaf + 1 : searchRoot;
        /* FILENAME.C:45-51 keeps I34M data below EUDATA, while IBMIO.C
         * G8102:2411-2413 launches SWOOSH from that installation's root.
         * This named layout permits one exact parent sibling, never an
         * expanded parent-tree search or another installation's logo. */
        if (m12_ascii_equals_ignore_case(leaf, "EUDATA") &&
            FSP_ParentDir(installRoot, sizeof(installRoot), searchRoot) &&
            FSP_FindUniqueFileIgnoreCase(installRoot, "SWOOSH", matchedPath,
                                         sizeof(matchedPath)) == 1 &&
            asset_file_matches_md5(matchedPath, pc34SwooshMd5s[0])) return 1;
    }
    matchedPath[0] = '\0';
    return asset_find_by_md5_list(searchRoot, pc34SwooshMd5s,
                                  matchedPath, (int)sizeof(matchedPath),
                                  &matchIndex, 32);
}

/* A36 AMIGAVID.C F1138:9-18 requires the FTL_DRIA_Video owner;
 * VDEOAMIG.C G3248 supplies F0441's driver palette increments. FILENAME.C
 * :23-25,85-100 selects the three original dungeon languages. Inventory
 * still authenticates the standard owner before a language is selected;
 * do not publish F/G-only packages until inventory handles that selection. */
static const char s_m12_a36_dungeon_hashes[] =
    "30028fb6a301ecb20127ef0b3af32b05;c0e1bf1b9c5578681879d624bb28e663;59e332cf47852d5c7c88a9538f0adcea";

static int m12_dm1_amiga36_package_ready(const char* graphics, int language) {
    char companion[ASSET_PATH_MAX], dungeonMd5[33];
    return graphics &&
        asset_file_matches_md5(graphics, "7f9458e4a3972d06e649a6fa85a7f34b") &&
        csb_v1_amiga_selected_companion(graphics, "VDEO.FTL", companion, sizeof(companion)) &&
        asset_file_matches_md5(companion, "d86f045085481448f6ae3db8d3d640d2") &&
        m12_dm1_default_dungeon_identity(graphics, "7f9458e4a3972d06e649a6fa85a7f34b",
            companion, dungeonMd5, language);
}

/* ReDMCSB LOADSAVE.C F0435:2336-2343 opens the selected installation's
 * dungeon. These original loose editions also have independently verified
 * startup media; an orphan graphics copy must not hide a later complete one. */
static const char* m12_dm1_loose_dungeon_md5(const char* graphicsMd5) {
    size_t i;
    if (!graphicsMd5) return NULL;
    if (strcmp(graphicsMd5, "7f9458e4a3972d06e649a6fa85a7f34b") == 0)
        return s_m12_a36_dungeon_hashes;
    if (strcmp(graphicsMd5, "491ca939f9abb33ceeb26619b841fe91") == 0)
        return "78848e1a2d3d5a11e5954deb8c7b772b";
    /* FILENAME.C:44-52 / LOADSAVE.C F0435:2374-2375 bind I34M's
     * standard EUDATA dungeon beside its own multilingual graphics. */
    if (strcmp(graphicsMd5, "fa6b1aa29e191418713bf2cda93d962e") == 0 ||
        strcmp(graphicsMd5, "f934d97e43e1ba6e5159839acbcd0611") == 0)
        return "766450c940651fc021c92fe5d0d0b3a6";
    for (i = 0U; i < sizeof(g_dm1Versions) / sizeof(g_dm1Versions[0]); ++i) {
        const M12_VersionSpec* spec = &g_dm1Versions[i];
        if (strcmp(graphicsMd5, spec->md5) == 0 &&
            (spec->architecture == M12_ARCH_ATARI_ST ||
             (spec->architecture == M12_ARCH_AMIGA &&
              strcmp(spec->versionId, "amiga36-multi") != 0))) {
            size_t required;
            for (required = 0U; g_requiredFiles[required].gameId; ++required)
                if (strcmp(g_requiredFiles[required].gameId, "dm1") == 0 &&
                    strcmp(g_requiredFiles[required].roleId, "dungeon") == 0)
                    return g_requiredFiles[required].md5;
        }
    }
    return NULL;
}

static int m12_dm1_dungeon_compatible(const char* graphicsMd5,
                                            const char* dungeonMd5) {
    size_t i;
    if (!graphicsMd5 || !dungeonMd5) return 0;
    if (!dm1_v1_dungeon_is_pc_towns_original_md5(dungeonMd5)) return 1;
    for (i = 0U; i < sizeof(g_dm1Versions) / sizeof(g_dm1Versions[0]); ++i)
        if (strcmp(graphicsMd5, g_dm1Versions[i].md5) == 0 &&
            (g_dm1Versions[i].architecture == M12_ARCH_ATARI_ST ||
             g_dm1Versions[i].architecture == M12_ARCH_AMIGA)) return 0;
    return 1;
}

/* The authentic PC 3.4 archive extraction used by the startup tests can put
 * GRAPHICS.DAT at the selected root while keeping its DUNGEON.DAT below
 * dos_extract/<edition>/.../DATA. Permit that owner only when the dungeon has
 * the catalogued PC34 hash and is the sole compatible world in the root. */
static int m12_path_is_under_ignore_case(const char* path, const char* root) {
    size_t length;
    size_t i;
    if (!path || !root) return 0;
    length = strlen(root);
    if (strlen(path) <= length) return 0;
    for (i = 0U; i < length; ++i) {
        int pathChar = (unsigned char)path[i];
        int rootChar = (unsigned char)root[i];
        if (pathChar == '\\') pathChar = '/';
        if (rootChar == '\\') rootChar = '/';
        if (m12_char_lower(pathChar) != m12_char_lower(rootChar)) return 0;
    }
    return path[length] == '/' || path[length] == '\\';
}

static int m12_dm1_pc34_nested_dungeon_path(const char* root,
                                             const char* candidate) {
    char editionRoot[ASSET_PATH_MAX];
    char dataDir[ASSET_PATH_MAX];
    size_t rootLength;
    int written;
    if (!root || !candidate ||
        !m12_ascii_equals_ignore_case(m12_path_leaf(candidate), "DUNGEON.DAT") ||
        !FSP_ParentDir(dataDir, sizeof(dataDir), candidate) ||
        !m12_ascii_equals_ignore_case(m12_path_leaf(dataDir), "DATA")) {
        return 0;
    }
    rootLength = strlen(root);
    while (rootLength > 1U &&
           (root[rootLength - 1U] == '/' || root[rootLength - 1U] == '\\'))
        --rootLength;
    if (rootLength == 0U || rootLength + 1U >= sizeof(editionRoot)) return 0;
    written = snprintf(editionRoot, sizeof(editionRoot),
                       "%.*s/dos_extract/Dungeon-Master_DOS_EN_Version-34",
                       (int)rootLength, root);
    if (written < 0 || (size_t)written >= sizeof(editionRoot)) return 0;
    /* The number of subdirectories below the original installation varies
     * between authentic archive repacks; the fixed DATA owner and hash gate
     * are the stable parts. */
    return m12_path_is_under_ignore_case(dataDir, editionRoot);
}

/* ReDMCSB LOADSAVE.C F0435 resolves the dungeon owned by the selected game
 * installation. Keep discovery inside that root and accept only one
 * catalogued world hash. A renamed DUNGEON may be found beside its graphics;
 * the one nested exception above is bound to authentic PC34 media. */
static int m12_dm1_find_unique_root_dungeon(
    const char* graphics, const char* graphicsMd5, const char* allowedHashes,
    char dungeon[ASSET_PATH_MAX]) {
    char graphicsParent[FSP_PATH_MAX];
    char hash[33];
    const char* cursor;
    char (*candidates)[ASSET_PATH_MAX];
    char selected[ASSET_PATH_MAX] = "";
    int matchCount = 0;
    if (!graphics || !allowedHashes || !allowedHashes[0] || !dungeon ||
        !FSP_ParentDir(graphicsParent, sizeof(graphicsParent), graphics)) {
        return 0;
    }
    candidates = calloc(256U, sizeof(*candidates));
    if (!candidates) return 0;
    cursor = allowedHashes;
    while (*cursor) {
        size_t length = strcspn(cursor, ";");
        int count;
        int i;
        if (length != 32U) {
            free(candidates);
            return 0;
        }
        memcpy(hash, cursor, 32U);
        hash[32] = '\0';
        count = asset_collect_files_by_md5(graphicsParent, hash, candidates,
                                           256U, 32);
        if (count < 0) {
            free(candidates);
            return 0;
        }
        for (i = 0; i < count; ++i) {
            char candidateParent[FSP_PATH_MAX];
            if (!FSP_ParentDir(candidateParent, sizeof(candidateParent),
                               candidates[i])) {
                continue;
            }
            if (strcmp(candidateParent, graphicsParent) != 0 &&
                (!graphicsMd5 ||
                 (strcmp(graphicsMd5, "fa6b1aa29e191418713bf2cda93d962e") != 0 &&
                  strcmp(graphicsMd5, "f934d97e43e1ba6e5159839acbcd0611") != 0) ||
                 !m12_dm1_pc34_nested_dungeon_path(graphicsParent, candidates[i])))
                continue;
            if (selected[0] && strcmp(selected, candidates[i]) != 0) {
                free(candidates);
                return 0;
            }
            m12_copy_string(selected, sizeof(selected), candidates[i]);
            ++matchCount;
        }
        cursor += length;
        if (*cursor == ';') ++cursor;
    }
    free(candidates);
    if (matchCount != 1 || !selected[0]) return 0;
    m12_copy_string(dungeon, ASSET_PATH_MAX, selected);
    return 1;
}

/* LOADSAVE.C F0435 keeps the default world beside its selected graphics.
 * Verify that role independently from TITLE.C startup companions. */
static int m12_dm1_default_dungeon_identity(const char* graphics,
    const char* graphicsMd5, char dungeon[ASSET_PATH_MAX], char actualMd5[33], int language) {
    char parent[FSP_PATH_MAX];
    const char* allowed = m12_dm1_world_hashes(graphicsMd5, language);
    const char* match;
    if (!allowed || !graphics) return 0;
    if (strstr(graphics, "::")) {
        if (!csb_v1_amiga_selected_companion(graphics,
                m12_dm1_world_name(graphicsMd5, language), dungeon, ASSET_PATH_MAX)) return 0;
    } else {
        int found;
        int namedSiblingPresent = 0;
        int namedSiblingMatches = 0;
        char siblingMd5[33];
        if (!FSP_ParentDir(parent, sizeof(parent), graphics)) return 0;
        found = FSP_FindUniqueFileIgnoreCase(parent,
            m12_dm1_world_name(graphicsMd5, language), dungeon, ASSET_PATH_MAX);
        if (found == 1) {
            namedSiblingPresent = 1;
            const char* siblingMatch;
            if (!asset_file_md5_hex(dungeon, siblingMd5)) {
                found = 0;
            } else {
                siblingMatch = strstr(allowed, siblingMd5);
                if (!siblingMatch ||
                    (siblingMatch != allowed && siblingMatch[-1] != ';') ||
                    (siblingMatch[32] != '\0' && siblingMatch[32] != ';')) {
                    found = 0;
                } else {
                    namedSiblingMatches = 1;
                }
            }
        }
        /* Only PC34 and the split Japanese Towns package allow renamed world
         * discovery. A missing named sibling may be replaced by one unique
         * same-directory match. For PC34, also search its fixed extraction
         * subtree when an unrelated edition's DUNGEON.DAT occupies the root;
         * the nested result still needs a catalogued hash and unique owner.
         * Invalid named siblings remain terminal for all other editions. */
        if (found == 0 && !namedSiblingMatches &&
            (!namedSiblingPresent ||
             strcmp(graphicsMd5, "fa6b1aa29e191418713bf2cda93d962e") == 0 ||
             strcmp(graphicsMd5, "f934d97e43e1ba6e5159839acbcd0611") == 0) &&
            (strcmp(graphicsMd5, "fa6b1aa29e191418713bf2cda93d962e") == 0 ||
             strcmp(graphicsMd5, "f934d97e43e1ba6e5159839acbcd0611") == 0 ||
             ((language == 1 || language == 2) &&
              strcmp(graphicsMd5, "7f9458e4a3972d06e649a6fa85a7f34b") == 0))) {
            if (!m12_dm1_find_unique_root_dungeon(graphics, graphicsMd5, allowed,
                                                  dungeon))
                return 0;
        } else if (found != 1) return 0;
    }
    if (!asset_file_md5_hex(dungeon, actualMd5)) return 0;
    if (!m12_dm1_dungeon_compatible(graphicsMd5, actualMd5)) return 0;
    match = strstr(allowed, actualMd5);
    if (!match || (match != allowed && match[-1] != ';') ||
        (match[32] != '\0' && match[32] != ';')) return 0;
    return 1;
}

/* Return a static filename only after its selected default world is known.
 * Admission and diagnostics share the original TITLE.C F0437 pairing table. */
static const char* m12_dm1_missing_startup_companion(const char* graphics,
    const char* graphicsMd5, const char* dungeonMd5, int language) {
    static const struct { const char* graphics; const char* swoosh; } amiga[] = {
        {"491ca939f9abb33ceeb26619b841fe91", "28d406007e99b0ae8da0c6f7fc7f183b"},
        {"6a2f135b53c2220f0251fa103e2a6e7e", "a0ffbcc7ae8cecac03128ddb32887ef4"},
        {"dd373954b3fb127db7387946131ea322", "1038138978975415571a878bb08f54be"},
        {"0679e39da9dcc2e855cb33c6c64ddcb5", "916cb3cd462e7582d2a39c73e40b3339"},
        {"b35931b55db649a1bd2d415b61b29801", "658db79c6bb87f3ab09eb7005cd91313"}
    };
    size_t i;
    /* ReDMCSB STARTUP2.C:1384 and 1444-1447 show the retail A20 path's
     * F0437 title and F0441 entrance. Firestaff's authenticated [HD] ADF
     * owner intentionally takes the direct IMG2 runtime route in
     * m11_selected_dm1_is_amiga_hd(), so that specific original medium does
     * not need the retail SWSH title companion. Keep this exception bound to
     * its exact nested original member and authenticated A20 graphics hash. */
    if (strcmp(graphicsMd5, "6a2f135b53c2220f0251fa103e2a6e7e") == 0 &&
        graphics && strstr(graphics,
            "::Dungeon Master (1988)(FTL)[HD].zip::"
            "Dungeon Master (1988)(FTL)[HD].adf::")) {
        return NULL;
    }
    if (strcmp(graphicsMd5, "7f9458e4a3972d06e649a6fa85a7f34b") == 0)
        return m12_dm1_amiga36_package_ready(graphics, language) ? NULL : "VDEO.FTL";
    if (strcmp(graphicsMd5, "f934d97e43e1ba6e5159839acbcd0611") == 0)
        return m12_dm1_pc34_multi_has_startup_media(graphics) ? NULL : "SWOOSH";
    /* A22G shares A20F's SWSH only with its exact game/dungeon tuple. */
    for (i = 0U; i < sizeof(amiga) / sizeof(amiga[0]); ++i) {
        if (strcmp(graphicsMd5, amiga[i].graphics) == 0) {
            char swoosh[ASSET_PATH_MAX], swooshMd5[33];
            if (!csb_v1_amiga_selected_companion(graphics, "swoosh", swoosh, sizeof(swoosh)) ||
                !asset_file_md5_hex(swoosh, swooshMd5)) return "swoosh";
            if (strcmp(swooshMd5, amiga[i].swoosh) == 0) return NULL;
            if (strcmp(graphicsMd5, "0679e39da9dcc2e855cb33c6c64ddcb5") == 0 &&
                strcmp(dungeonMd5, "59e332cf47852d5c7c88a9538f0adcea") == 0 &&
                strcmp(swooshMd5, "1038138978975415571a878bb08f54be") == 0) {
                if (csb_v1_amiga_selected_companion(graphics, "dm", swoosh, sizeof(swoosh)) &&
                    asset_file_md5_hex(swoosh, swooshMd5) &&
                    strcmp(swooshMd5, "e8fc5da52d69aa61b8b5ac7b2e294ebd") == 0) return NULL;
                return "dm";
            }
            return "swoosh";
        }
    }
    return NULL;
}

static int m12_dm1_complete_default_owner(const char* graphics,
                                        const char* graphicsMd5,
                                        char dungeon[ASSET_PATH_MAX], int language) {
    char actualMd5[33];
    return m12_dm1_default_dungeon_identity(graphics, graphicsMd5, dungeon, actualMd5, language) &&
        !m12_dm1_missing_startup_companion(graphics, graphicsMd5, actualMd5, language);
}

static const char* m12_effective_required_md5(const M12_RequiredFileSpec* spec) {
#ifdef FIRESTAFF_ASSET_STATUS_TESTING
    if (spec && strcmp(spec->gameId, "dm1") == 0 &&
        strcmp(spec->roleId, "dungeon") == 0 &&
        g_m12TestDm1DungeonMd5[0] != '\0') {
        return g_m12TestDm1DungeonMd5;
    }
    if (spec && strcmp(spec->gameId, "csb") == 0 &&
        strcmp(spec->roleId, "dungeon") == 0 &&
        g_m12TestCsbDungeonMd5[0] != '\0') {
        return g_m12TestCsbDungeonMd5;
    }
    if (spec && strcmp(spec->gameId, "dm2") == 0 &&
        strcmp(spec->roleId, "dungeon") == 0 &&
        g_m12TestDm2DungeonMd5[0] != '\0') {
        return g_m12TestDm2DungeonMd5;
    }
    if (spec && strcmp(spec->gameId, "nexus") == 0 &&
        strcmp(spec->roleId, "data") == 0 &&
        g_m12TestNexusDataMd5[0] != '\0') {
        return g_m12TestNexusDataMd5;
    }
#endif
    return spec ? spec->md5 : NULL;
}

static int m12_try_match_version(const char* root,
                                 const M12_VersionSpec* spec,
                                 char matchedPath[M12_ASSET_DATA_DIR_CAPACITY],
                                 char matchedMd5[M12_ASSET_MD5_CAPACITY]) {
    char path[ASSET_PATH_MAX];
    const char* md5 = m12_effective_version_md5(spec);
    if (!root || !spec || !spec->names || !md5 || md5[0] == 0) {
        return 0;
    }
#ifdef FIRESTAFF_ASSET_STATUS_TESTING
    g_m12ScanMetrics.versionHashLookups++;
#endif
    if (!asset_find_by_md5(root, md5, path, (int)sizeof(path), 32)) {
        return 0;
    }
    m12_copy_string(matchedPath, M12_ASSET_DATA_DIR_CAPACITY, path);
    m12_copy_string(matchedMd5, M12_ASSET_MD5_CAPACITY, md5);
    return 1;
}

static int m12_try_match_version_fast_candidates(
    const char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
    size_t rootCount,
    const M12_VersionSpec* spec,
    char matchedPath[M12_ASSET_DATA_DIR_CAPACITY],
    char matchedMd5[M12_ASSET_MD5_CAPACITY],
    size_t* matchedRootIndex) {
    const char* const* subdirs;
    const char* md5 = m12_effective_version_md5(spec);
    size_t rootIndex;
    if (matchedRootIndex) {
        *matchedRootIndex = rootCount;
    }
    if (!roots || !spec || !spec->names || !md5 || md5[0] == '\0') {
        return 0;
    }
    subdirs = m12_fast_candidate_subdirs_for_game(spec->gameId);
    if (!subdirs) {
        return 0;
    }
    for (rootIndex = 0U; rootIndex < rootCount; ++rootIndex) {
        size_t subdirIndex;
        for (subdirIndex = 0U; subdirs[subdirIndex] != NULL; ++subdirIndex) {
            char dir[M12_ASSET_DATA_DIR_CAPACITY];
            size_t nameIndex;
            if (!m12_join_optional_subdir(dir, sizeof(dir),
                                          roots[rootIndex],
                                          subdirs[subdirIndex])) {
                continue;
            }
            for (nameIndex = 0U; spec->names[nameIndex] != NULL; ++nameIndex) {
                char path[M12_ASSET_DATA_DIR_CAPACITY];
                if (!FSP_JoinPath(path, sizeof(path), dir, spec->names[nameIndex])) {
                    continue;
                }
                /* Fast named candidates are ordinary files. Use the same
                 * metadata-validated physical-file hash cache as the
                 * recursive finder; recomputing each large DAT here made
                 * every startup scan hash the same unchanged files again. */
                if (asset_file_matches_md5(path, md5)) {
                    m12_copy_string(matchedPath, M12_ASSET_DATA_DIR_CAPACITY, path);
                    m12_copy_string(matchedMd5, M12_ASSET_MD5_CAPACITY, md5);
                    if (matchedRootIndex) {
                        *matchedRootIndex = rootIndex;
                    }
                    return 1;
                }
            }
        }
    }
    return 0;
}

static int m12_theron_version_index_for_md5(const char* md5) {
    size_t i;
    if (!md5) {
        return -1;
    }
#ifdef FIRESTAFF_ASSET_STATUS_TESTING
    if (g_m12TestTheronTrack02Md5[0] != '\0' &&
        strcmp(md5, g_m12TestTheronTrack02Md5) == 0) {
        return 0;
    }
#endif
    for (i = 0U; i < sizeof(g_theronVersions) / sizeof(g_theronVersions[0]); ++i) {
        if (g_theronVersions[i].md5 &&
            strcmp(g_theronVersions[i].md5, md5) == 0) {
            return (int)i;
        }
    }
    return -1;
}

static int m12_nexus_version_index_for_md5(const char* md5) {
    size_t i;
    if (!md5) {
        return -1;
    }
#ifdef FIRESTAFF_ASSET_STATUS_TESTING
    if (g_m12TestNexusDataMd5[0] != '\0' &&
        strcmp(md5, g_m12TestNexusDataMd5) == 0) {
        return 0;
    }
#endif
    for (i = 0U; i < sizeof(g_nexusVersions) / sizeof(g_nexusVersions[0]); ++i) {
        if (g_nexusVersions[i].md5 &&
            g_nexusVersions[i].md5[0] != '\0' &&
            strcmp(g_nexusVersions[i].md5, md5) == 0) {
            return (int)i;
        }
    }
    return -1;
}

static int m12_nexus_extracted_profile_index(const char* versionId) {
    size_t i;
    if (!versionId) return -1;
    for (i = 0U; i < sizeof(g_nexusVersions) / sizeof(g_nexusVersions[0]); ++i) {
        if (g_nexusVersions[i].versionId &&
            strcmp(g_nexusVersions[i].versionId, versionId) == 0) {
            return (int)i;
        }
    }
    return -1;
}

/* Resolve a materialized Saturn tree by a canonical regional RLOWFIX plus at
 * least two independently localized UI members. Every present fingerprint
 * member must agree with the RLOWFIX region; shared DM.BIN is never evidence
 * for Japanese ownership. */
static int m12_nexus_resolve_extracted_profile(
    const char* root,
    int* outVersionIndex,
    char matchedPath[M12_ASSET_DATA_DIR_CAPACITY],
    char matchedMd5[M12_ASSET_MD5_CAPACITY]) {
    static const char* const memberNames[] = {
        "TITLE.BIN", "MENU.BPK", "FONT256.S2D", NULL
    };
    char path[M12_ASSET_DATA_DIR_CAPACITY];
    char actualMd5[M12_ASSET_MD5_CAPACITY];
    const char* expectedMd5;
    int regionIndex = -1;
    int versionIndex;
    int matchedMembers = 0;
    size_t i;
    if (outVersionIndex) *outVersionIndex = -1;
    if (!root || !FSP_DirExists(root) ||
        !FSP_JoinPath(path, sizeof(path), root, "RLOWFIX.BIN") ||
        !m12_file_md5_hex(path, actualMd5)) {
        return 0;
    }
    for (i = 0U; g_nexusExtractedRegions[i].versionId; ++i) {
        if (strcmp(actualMd5, g_nexusExtractedRegions[i].rlowfixMd5) == 0) {
            regionIndex = (int)i;
            break;
        }
    }
    if (regionIndex < 0) return 0;

    for (i = 0U; memberNames[i]; ++i) {
        if (!FSP_JoinPath(path, sizeof(path), root, memberNames[i])) return 0;
        if (!FSP_FileExists(path)) continue;
        expectedMd5 = i == 0U ? g_nexusExtractedRegions[regionIndex].titleMd5
                     : i == 1U ? g_nexusExtractedRegions[regionIndex].menuMd5
                               : g_nexusExtractedRegions[regionIndex].fontMd5;
        if (!m12_file_md5_hex(path, actualMd5) ||
            strcmp(actualMd5, expectedMd5) != 0) {
            return 0;
        }
        matchedMembers++;
    }
    if (matchedMembers < 2) return 0;

    versionIndex = m12_nexus_extracted_profile_index(
        g_nexusExtractedRegions[regionIndex].versionId);
    if (versionIndex < 0 ||
        !FSP_JoinPath(path, sizeof(path), root, "RLOWFIX.BIN") ||
        !m12_file_md5_hex(path, actualMd5)) {
        return 0;
    }
    if (matchedPath) {
        m12_copy_string(matchedPath, M12_ASSET_DATA_DIR_CAPACITY, path);
    }
    if (matchedMd5) {
        m12_copy_string(matchedMd5, M12_ASSET_MD5_CAPACITY, actualMd5);
    }
    if (outVersionIndex) *outVersionIndex = versionIndex;
    return 1;
}

/* The Nexus engine prefers a complete extracted tree over any co-located
 * image. If that tree is present, sibling ISO identities cannot own its
 * runtime route unless their region agrees with the extracted fingerprint. */
static int m12_nexus_has_extracted_owner(const char* root) {
    char path[M12_ASSET_DATA_DIR_CAPACITY];
    if (!root || !FSP_DirExists(root) ||
        !FSP_JoinPath(path, sizeof(path), root, "DM.BIN") ||
        !asset_file_matches_md5(
            path, "e88d60859f65f08fa622e1992b02280f") ||
        !FSP_JoinPath(path, sizeof(path), root, "LEV01.DGN")) {
        return 0;
    }
    return FSP_FileExists(path);
}

static int m12_nexus_find_extracted_owner_root(
    const char* searchRoot,
    char outRoot[M12_ASSET_DATA_DIR_CAPACITY]) {
    if (!searchRoot || !outRoot) return 0;
    if (m12_nexus_has_extracted_owner(searchRoot)) {
        m12_copy_string(outRoot, M12_ASSET_DATA_DIR_CAPACITY, searchRoot);
        return 1;
    }
    if (FSP_JoinPath(outRoot, M12_ASSET_DATA_DIR_CAPACITY,
                     searchRoot, "nexus") &&
        m12_nexus_has_extracted_owner(outRoot)) {
        return 1;
    }
    outRoot[0] = '\0';
    return 0;
}

#define M12_NEXUS_CUE_CANDIDATE_MAX 64U

static int m12_nexus_path_has_cue_extension(const char* path) {
    const char* extension = path ? strrchr(path, '.') : NULL;
    return extension && m12_ascii_equals_ignore_case(extension, ".cue");
}

static int m12_nexus_collect_cue_paths(
    const char* directory,
    char paths[M12_NEXUS_CUE_CANDIDATE_MAX][M12_ASSET_DATA_DIR_CAPACITY],
    size_t* outCount) {
    size_t count = 0U;
    if (outCount) *outCount = 0U;
    if (!directory || !FSP_DirExists(directory) || !outCount) return 0;
#ifdef _WIN32
    {
        WIN32_FIND_DATAA entry;
        char pattern[M12_ASSET_DATA_DIR_CAPACITY];
        HANDLE search;
        if (!FSP_JoinPath(pattern, sizeof(pattern), directory, "*")) return 0;
        search = FindFirstFileA(pattern, &entry);
        if (search == INVALID_HANDLE_VALUE) {
            DWORD error = GetLastError();
            return error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND;
        }
        do {
            char path[M12_ASSET_DATA_DIR_CAPACITY];
            if ((entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0U ||
                !m12_nexus_path_has_cue_extension(entry.cFileName)) continue;
            if (count >= M12_NEXUS_CUE_CANDIDATE_MAX ||
                !FSP_JoinPath(path, sizeof(path), directory, entry.cFileName) ||
                !FSP_FileExists(path)) {
                FindClose(search);
                return 0;
            }
            m12_copy_string(paths[count++], M12_ASSET_DATA_DIR_CAPACITY, path);
        } while (FindNextFileA(search, &entry));
        if (GetLastError() != ERROR_NO_MORE_FILES) {
            FindClose(search);
            return 0;
        }
        FindClose(search);
    }
#else
    {
        DIR* dir = opendir(directory);
        struct dirent* entry;
        if (!dir) return 0;
        for (;;) {
            char path[M12_ASSET_DATA_DIR_CAPACITY];
            errno = 0;
            entry = readdir(dir);
            if (!entry) {
                int readError = errno;
                if (closedir(dir) != 0 || readError != 0) return 0;
                break;
            }
            if (!m12_nexus_path_has_cue_extension(entry->d_name)) continue;
            if (!FSP_JoinPath(path, sizeof(path), directory, entry->d_name) ||
                FSP_DirExists(path) || !FSP_FileExists(path) ||
                count >= M12_NEXUS_CUE_CANDIDATE_MAX) {
                closedir(dir);
                return 0;
            }
            m12_copy_string(paths[count++], M12_ASSET_DATA_DIR_CAPACITY, path);
        }
    }
#endif
    {
        size_t i;
        for (i = 0U; i < count; ++i) {
            size_t j = i;
            while (j > 0U && strcmp(paths[j], paths[j - 1U]) < 0) {
                char swap[M12_ASSET_DATA_DIR_CAPACITY];
                memcpy(swap, paths[j], sizeof(swap));
                memcpy(paths[j], paths[j - 1U], sizeof(swap));
                memcpy(paths[j - 1U], swap, sizeof(swap));
                --j;
            }
        }
    }
    *outCount = count;
    return 1;
}

static int m12_nexus_iso_member_md5(Nexus_ISOReader* reader,
                                    const char* memberName,
                                    char outMd5[M12_ASSET_MD5_CAPACITY]) {
    const Nexus_ISOFile* member;
    uint8_t* bytes;
    int readSize;
    int result;
    if (!reader || !memberName || !outMd5 ||
        !(member = nexus_iso_find(reader, memberName)) || member->is_dir ||
        member->size == 0U || member->size > 64U * 1024U * 1024U ||
        member->size > (uint32_t)INT_MAX) return 0;
    bytes = (uint8_t*)malloc((size_t)member->size);
    if (!bytes) return 0;
    readSize = nexus_iso_read_file(reader, member, bytes, (int)member->size);
    result = readSize == (int)member->size &&
        m12_bytes_md5_hex(bytes, (size_t)readSize, outMd5);
    free(bytes);
    return result;
}

static int m12_nexus_cue_version_index_for_region(
    const M12_NexusExtractedRegionSpec* region) {
    const char* cueVersionId;
    if (!region || !region->versionId) return -1;
    if (strcmp(region->versionId, "nexus-saturn-jp") == 0) {
        cueVersionId = "nexus-saturn-jp-cue";
    } else if (strcmp(region->versionId, "nexus-saturn-en-extracted") == 0) {
        cueVersionId = "nexus-saturn-en-cue";
    } else if (strcmp(region->versionId, "nexus-saturn-fr-extracted") == 0) {
        cueVersionId = "nexus-saturn-fr-cue";
    } else {
        return -1;
    }
    return m12_nexus_extracted_profile_index(cueVersionId);
}

/* Region identity comes from the opened CUE data track, never its filename or
 * neighboring files. The receipt proves that every declared payload exists;
 * it does not authenticate the contents of CDDA tracks. */
static int m12_nexus_resolve_cue_profile(
    const char* cuePath,
    int* outVersionIndex,
    char outCueMd5[M12_ASSET_MD5_CAPACITY]) {
    Nexus_ISOReader reader;
    Nexus_ISO_CueMediaReceipt mediaReceipt;
    char actualMd5[M12_ASSET_MD5_CAPACITY];
    size_t regionIndex;
    int opened;
    if (outVersionIndex) *outVersionIndex = -1;
    if (outCueMd5) outCueMd5[0] = '\0';
    if (!cuePath || !m12_nexus_path_has_cue_extension(cuePath) ||
        !FSP_FileExists(cuePath) || !outVersionIndex || !outCueMd5) return 0;
    memset(&reader, 0, sizeof(reader));
    opened = nexus_iso_open_cue(&reader, cuePath);
    if (opened <= 0 || !nexus_iso_is_nexus(&reader) ||
        nexus_iso_cue_media_receipt(cuePath, &mediaReceipt) != 0 ||
        !mediaReceipt.valid || mediaReceipt.declared_file_count == 0 ||
        !m12_nexus_iso_member_md5(&reader, "DM.BIN", actualMd5) ||
        strcmp(actualMd5, "e88d60859f65f08fa622e1992b02280f") != 0 ||
        !m12_nexus_iso_member_md5(&reader, "RLOWFIX.BIN", actualMd5)) {
        nexus_iso_close(&reader);
        return 0;
    }
    for (regionIndex = 0U;
         g_nexusExtractedRegions[regionIndex].versionId;
         ++regionIndex) {
        static const char* const memberNames[] = {
            "TITLE.BIN", "MENU.BPK", "FONT256.S2D", NULL
        };
        const M12_NexusExtractedRegionSpec* region =
            &g_nexusExtractedRegions[regionIndex];
        const char* expectedMd5;
        int matchedMembers = 0;
        size_t memberIndex;
        int versionIndex;
        if (strcmp(actualMd5, region->rlowfixMd5) != 0) continue;
        for (memberIndex = 0U; memberNames[memberIndex]; ++memberIndex) {
            const Nexus_ISOFile* member =
                nexus_iso_find(&reader, memberNames[memberIndex]);
            if (!member) continue;
            expectedMd5 = memberIndex == 0U ? region->titleMd5
                         : memberIndex == 1U ? region->menuMd5
                                            : region->fontMd5;
            if (!m12_nexus_iso_member_md5(&reader, memberNames[memberIndex],
                                          actualMd5) ||
                strcmp(actualMd5, expectedMd5) != 0) {
                nexus_iso_close(&reader);
                return 0;
            }
            ++matchedMembers;
        }
        versionIndex = matchedMembers >= 2
            ? m12_nexus_cue_version_index_for_region(region) : -1;
        if (versionIndex < 0 || !m12_file_md5_hex(cuePath, outCueMd5)) {
            nexus_iso_close(&reader);
            return 0;
        }
        *outVersionIndex = versionIndex;
        nexus_iso_close(&reader);
        return 1;
    }
    nexus_iso_close(&reader);
    return 0;
}

static int m12_nexus_unique_cue_source_in_directory(
    const char* directory,
    char outCuePath[M12_ASSET_DATA_DIR_CAPACITY],
    char outCueMd5[M12_ASSET_MD5_CAPACITY],
    int* outVersionIndex) {
    char paths[M12_NEXUS_CUE_CANDIDATE_MAX][M12_ASSET_DATA_DIR_CAPACITY];
    char matchedPath[M12_ASSET_DATA_DIR_CAPACITY];
    char matchedMd5[M12_ASSET_MD5_CAPACITY];
    size_t count = 0U;
    size_t i;
    int matched = 0;
    if (outCuePath) outCuePath[0] = '\0';
    if (outCueMd5) outCueMd5[0] = '\0';
    if (outVersionIndex) *outVersionIndex = -1;
    if (!outCuePath || !outCueMd5 || !outVersionIndex ||
        !m12_nexus_collect_cue_paths(directory, paths, &count)) return 0;
    for (i = 0U; i < count; ++i) {
        int versionIndex = -1;
        if (!m12_nexus_resolve_cue_profile(paths[i], &versionIndex,
                                            matchedMd5)) continue;
        if (matched++) return 0;
        m12_copy_string(matchedPath, sizeof(matchedPath), paths[i]);
        m12_copy_string(outCueMd5, M12_ASSET_MD5_CAPACITY, matchedMd5);
        *outVersionIndex = versionIndex;
    }
    if (matched != 1) return 0;
    m12_copy_string(outCuePath, M12_ASSET_DATA_DIR_CAPACITY, matchedPath);
    return 1;
}

static int m12_nexus_cue_has_game_tree(const char* cuePath) {
    Nexus_ISOReader reader;
    int opened;
    int isNexus;
    if (!cuePath || !m12_nexus_path_has_cue_extension(cuePath)) return 0;
    memset(&reader, 0, sizeof(reader));
    opened = nexus_iso_open_cue(&reader, cuePath);
    isNexus = opened > 0 && nexus_iso_is_nexus(&reader);
    nexus_iso_close(&reader);
    return isNexus;
}

static int m12_admit_nexus_cue_directory_sources(
    M12_AssetStatus* status,
    int gameIndex,
    const char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
    size_t rootCount) {
    char directories[M12_SEARCH_ROOT_COUNT * 2U][M12_ASSET_DATA_DIR_CAPACITY];
    char cuePaths[M12_ASSET_MAX_VERSIONS_PER_GAME]
                 [M12_ASSET_DATA_DIR_CAPACITY];
    char cueMd5s[M12_ASSET_MAX_VERSIONS_PER_GAME][M12_ASSET_MD5_CAPACITY];
    unsigned int cueCounts[M12_ASSET_MAX_VERSIONS_PER_GAME] = {0U};
    size_t directoryCount = 0U;
    size_t rootIndex;
    size_t directoryIndex;
    size_t versionIndex;
    int admitted = 0;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT ||
        strcmp(g_games[gameIndex].gameId, "nexus") != 0) return 0;
    /* Keep existing extracted, full-image, and archive owners authoritative.
     * The menu selects its first matched catalogue row, so publishing CUE
     * role data beside an earlier owner would split the visible receipt from
     * the runtime source. CUE admission is the fallback when no such owner
     * was found. */
    for (versionIndex = 0U; versionIndex < g_games[gameIndex].versionCount;
         ++versionIndex) {
        if (status->versions[gameIndex][versionIndex].matched) return 0;
    }
    memset(directories, 0, sizeof(directories));
    memset(cuePaths, 0, sizeof(cuePaths));
    memset(cueMd5s, 0, sizeof(cueMd5s));
    for (rootIndex = 0U; rootIndex < rootCount; ++rootIndex) {
        char candidates[2][M12_ASSET_DATA_DIR_CAPACITY];
        size_t candidateCount = 1U;
        size_t candidateIndex;
        char child[M12_ASSET_DATA_DIR_CAPACITY];
        m12_copy_string(candidates[0], sizeof(candidates[0]), roots[rootIndex]);
        if (FSP_JoinPath(child, sizeof(child), roots[rootIndex], "nexus") &&
            FSP_DirExists(child)) {
            m12_copy_string(candidates[candidateCount++],
                            sizeof(candidates[0]), child);
        }
        for (candidateIndex = 0U; candidateIndex < candidateCount;
             ++candidateIndex) {
            size_t prior;
            int duplicate = 0;
            if (!FSP_DirExists(candidates[candidateIndex]) ||
                m12_nexus_has_extracted_owner(candidates[candidateIndex])) continue;
            for (prior = 0U; prior < directoryCount; ++prior) {
                if (m12_same_path(directories[prior], candidates[candidateIndex])) {
                    duplicate = 1;
                    break;
                }
            }
            if (!duplicate && directoryCount < M12_SEARCH_ROOT_COUNT * 2U) {
                m12_copy_string(directories[directoryCount++],
                                sizeof(directories[0]), candidates[candidateIndex]);
            }
        }
    }
    for (directoryIndex = 0U; directoryIndex < directoryCount; ++directoryIndex) {
        char paths[M12_NEXUS_CUE_CANDIDATE_MAX]
                  [M12_ASSET_DATA_DIR_CAPACITY];
        size_t pathCount = 0U;
        size_t pathIndex;
        if (!m12_nexus_collect_cue_paths(directories[directoryIndex], paths,
                                          &pathCount)) continue;
        for (pathIndex = 0U; pathIndex < pathCount; ++pathIndex) {
            int cueVersionIndex = -1;
            char cueMd5[M12_ASSET_MD5_CAPACITY];
            if (!m12_nexus_resolve_cue_profile(paths[pathIndex],
                                                &cueVersionIndex, cueMd5) ||
                cueVersionIndex < 0 ||
                cueVersionIndex >= (int)g_games[gameIndex].versionCount) continue;
            if (cueCounts[cueVersionIndex]++ == 0U) {
                m12_copy_string(cuePaths[cueVersionIndex],
                                sizeof(cuePaths[cueVersionIndex]), paths[pathIndex]);
                m12_copy_string(cueMd5s[cueVersionIndex],
                                sizeof(cueMd5s[cueVersionIndex]), cueMd5);
            }
        }
    }
    for (versionIndex = 0U; versionIndex < g_games[gameIndex].versionCount;
         ++versionIndex) {
        M12_AssetVersionStatus* version;
        size_t requiredIndex;
        if (cueCounts[versionIndex] != 1U) continue;
        version = &status->versions[gameIndex][versionIndex];
        version->matched = 1;
        m12_copy_string(version->matchedPath, sizeof(version->matchedPath),
                        cuePaths[versionIndex]);
        m12_copy_string(version->matchedMd5, sizeof(version->matchedMd5),
                        cueMd5s[versionIndex]);
        m12_copy_string(status->runtimeDataDirs[gameIndex],
                        sizeof(status->runtimeDataDirs[gameIndex]),
                        cuePaths[versionIndex]);
        status->originalFileCandidateFound = 1;
        if (!admitted) {
            for (requiredIndex = 0U;
                 requiredIndex < status->requiredFileCounts[gameIndex];
                 ++requiredIndex) {
                M12_AssetRequiredFileStatus* required =
                    &status->requiredFiles[gameIndex][requiredIndex];
                if (!required->roleId || strcmp(required->roleId, "data") != 0) {
                    continue;
                }
                required->matched = 1;
                m12_copy_string(required->matchedPath,
                                sizeof(required->matchedPath),
                                cuePaths[versionIndex]);
                m12_copy_string(required->sourcePath,
                                sizeof(required->sourcePath),
                                cuePaths[versionIndex]);
                m12_copy_string(required->matchedHash,
                                sizeof(required->matchedHash),
                                cueMd5s[versionIndex]);
            }
        }
        admitted = 1;
    }
    return admitted;
}

static int m12_nexus_path_is_fan_translation_container(const char* path) {
    char container[ASSET_PATH_MAX];
    char md5[M12_ASSET_MD5_CAPACITY];
    const char* separator;
    if (!path || !m12_path_is_virtual_asset(path)) {
        return 0;
    }
    separator = strstr(path, "::");
    if (!separator || separator == path ||
        (size_t)(separator - path) >= sizeof(container)) {
        return 0;
    }
    memcpy(container, path, (size_t)(separator - path));
    container[separator - path] = '\0';
    if (!m12_file_md5_hex(container, md5)) {
        return 0;
    }
    return strcmp(md5, "cf158b32f342c168fc570d36a0f1c637") == 0 ||
           strcmp(md5, "2efb0e8c41f01dea3faa41328ce87f46") == 0;
}

static void m12_init_version_metadata(M12_AssetStatus* status) {
    int gameIndex;
    if (!status) {
        return;
    }
    for (gameIndex = 0; gameIndex < M12_ASSET_GAME_COUNT; ++gameIndex) {
        const M12_GameVersionSpec* gameSpec = &g_games[gameIndex];
        size_t i;
        for (i = 0U; i < gameSpec->versionCount; ++i) {
            M12_AssetVersionStatus* version = &status->versions[gameIndex][i];
            memset(version, 0, sizeof(*version));
            version->gameId = gameSpec->versions[i].gameId;
            version->versionId = gameSpec->versions[i].versionId;
            version->label = gameSpec->versions[i].label;
            version->shortLabel = gameSpec->versions[i].shortLabel;
        }
    }
}

static void m12_init_required_file_metadata(M12_AssetStatus* status,
                                            int gameIndex) {
    const char* gameId;
    size_t i;
    size_t count = 0U;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT) {
        return;
    }
    gameId = g_games[gameIndex].gameId;
    for (i = 0U; g_requiredFiles[i].gameId != NULL; ++i) {
        const M12_RequiredFileSpec* spec = &g_requiredFiles[i];
        M12_AssetRequiredFileStatus* fileStatus;
        if (strcmp(spec->gameId, gameId) != 0) {
            continue;
        }
        if (count >= M12_ASSET_MAX_REQUIRED_FILES_PER_GAME) {
            break;
        }
        fileStatus = &status->requiredFiles[gameIndex][count++];
        memset(fileStatus, 0, sizeof(*fileStatus));
        fileStatus->gameId = spec->gameId;
        fileStatus->roleId = spec->roleId;
        fileStatus->label = spec->label;
        fileStatus->required = 1;
    }
    status->requiredFileCounts[gameIndex] = count;
}

static int m12_path_is_theron_specific_dir(const char* path) {
    char parent[M12_ASSET_DATA_DIR_CAPACITY];
    if (!path || path[0] == '\0' || !FSP_DirExists(path)) {
        return 0;
    }
    if (m12_path_tail_equals(path, "theron")) {
        return 1;
    }
    if (!FSP_ParentDir(parent, sizeof(parent), path)) {
        return 0;
    }
    if ((m12_path_tail_equals(path, "jp") ||
         m12_path_tail_equals(path, "us")) &&
        m12_path_tail_equals(parent, "theron")) {
        return 1;
    }
    if ((m12_path_tail_equals(path, "japan") ||
         m12_path_tail_equals(path, "usa")) &&
        m12_path_tail_equals(parent, "theron-extras")) {
        return 1;
    }
    return 0;
}

static int m12_path_is_nexus_specific_dir(const char* path) {
    char parent[M12_ASSET_DATA_DIR_CAPACITY];
    if (!path || path[0] == '\0' || !FSP_DirExists(path)) {
        return 0;
    }
    if (m12_path_tail_equals(path, "nexus")) {
        return 1;
    }
    if (!FSP_ParentDir(parent, sizeof(parent), path)) {
        return 0;
    }
    if ((m12_path_tail_equals(path, "saturn-ja") ||
         m12_path_tail_equals(path, "saturn-jp")) &&
        m12_path_tail_equals(parent, "nexus-extras")) {
        return 1;
    }
    return 0;
}

static int m12_derive_theron_runtime_root_for_file(
    const char* filePath,
    char runtimeRoot[M12_ASSET_DATA_DIR_CAPACITY]) {
    char containerPath[M12_ASSET_DATA_DIR_CAPACITY];
    char parent[M12_ASSET_DATA_DIR_CAPACITY];
    char grandparent[M12_ASSET_DATA_DIR_CAPACITY];
    char greatgrandparent[M12_ASSET_DATA_DIR_CAPACITY];
    const char* separator = filePath ? strstr(filePath, "::") : NULL;
    const char* path = filePath;
    if (!filePath || !runtimeRoot) return 0;
    if (separator) {
        size_t containerLength = (size_t)(separator - filePath);
        if (containerLength == 0u || containerLength >= sizeof(containerPath)) {
            return 0;
        }
        memcpy(containerPath, filePath, containerLength);
        containerPath[containerLength] = '\0';
        path = containerPath;
    }
    if (!FSP_ParentDir(parent, sizeof(parent), path)) {
        return 0;
    }
    if (FSP_ParentDir(grandparent, sizeof(grandparent), parent)) {
        if (m12_path_tail_equals(parent, "theron")) {
            m12_copy_string(runtimeRoot, M12_ASSET_DATA_DIR_CAPACITY, grandparent);
            return 1;
        }
        if ((m12_path_tail_equals(parent, "jp") ||
             m12_path_tail_equals(parent, "us")) &&
            m12_path_tail_equals(grandparent, "theron") &&
            FSP_ParentDir(greatgrandparent, sizeof(greatgrandparent), grandparent)) {
            m12_copy_string(runtimeRoot, M12_ASSET_DATA_DIR_CAPACITY, greatgrandparent);
            return 1;
        }
    }
    m12_copy_string(runtimeRoot, M12_ASSET_DATA_DIR_CAPACITY, parent);
    return 1;
}

static int m12_try_match_direct_theron_request(
    const char* requestedDataDir,
    char matchedPath[M12_ASSET_DATA_DIR_CAPACITY],
    char matchedMd5[M12_ASSET_MD5_CAPACITY],
    char runtimeRoot[M12_ASSET_DATA_DIR_CAPACITY],
    int* outVersionIndex) {
    char md5[M12_ASSET_MD5_CAPACITY];
    int versionIndex;
    size_t i;
    if (outVersionIndex) {
        *outVersionIndex = -1;
    }
    if (!requestedDataDir || requestedDataDir[0] == '\0') {
        return 0;
    }
    /* Publish the exact Track 02 span of a selected original CloneCD.
     * Keep the descriptor as the configured data directory for native binding. */
    {
        const char *ext=strrchr(requestedDataDir,'.');
        if (ext && strlen(ext)==4 &&
            (ext[1]=='c' || ext[1]=='C') && (ext[2]=='c' || ext[2]=='C') &&
            (ext[3]=='d' || ext[3]=='D')) {
            char img[M12_ASSET_DATA_DIR_CAPACITY],sub[M12_ASSET_DATA_DIR_CAPACITY];
            TheronV1CdToc toc;
            if (!theron_v1_native_clonecd_paths_us(requestedDataDir,img,sizeof img,
                    sub,sizeof sub,matchedPath,M12_ASSET_DATA_DIR_CAPACITY,&toc) ||
                !m12_file_md5_hex(matchedPath,md5) ||
                strcmp(md5,THERON_TRACK02_MD5_US_CLONECD_BIN))
                return 0;
            /* The native owner must receive the selected descriptor, not
             * its parent directory, even when other packages are nearby. */
            m12_copy_string(runtimeRoot,M12_ASSET_DATA_DIR_CAPACITY,requestedDataDir);
            versionIndex=m12_theron_version_index_for_md5(md5);
            if (versionIndex<0) return 0;
            m12_copy_string(matchedMd5,M12_ASSET_MD5_CAPACITY,md5);
            if (outVersionIndex) *outVersionIndex=versionIndex;
            return 1;
        }
    }
    if (FSP_FileExists(requestedDataDir) ||
        m12_path_is_virtual_asset(requestedDataDir)) {
        const char* payloadPath = requestedDataDir;
        const char* extension = strrchr(requestedDataDir, '.');
        FirestaffTheronMediaStatus cueMedia;
        Theron_V1Track02RawMediaIntakeReceipt intake;
        /* Raw intake owns CUE layout validation and the documented US split
         * ISO materialization.  Do this before the generic classifier, which
         * must never treat an End extent as a complete Track 02. */
        if (!(extension && (strcmp(extension, ".zip") == 0 ||
                            strcmp(extension, ".ZIP") == 0)) &&
            theron_v1_track02_raw_media_intake_discover(requestedDataDir,
                                                         &intake) &&
            intake.status == THERON_V1_TRACK02_MEDIA_INTAKE_READY) {
            payloadPath = intake.payload_path;
            m12_copy_string(md5, sizeof(md5), intake.track02_md5);
        } else {
            if (FirestaffTheronMedia_ClassifyPath(requestedDataDir, &cueMedia) == 0 &&
                cueMedia.has_valid_track02_mode1 &&
                cueMedia.track02_path[0] != '\0' &&
                (m12_path_is_virtual_asset(cueMedia.track02_path) ||
                 FSP_FileExists(cueMedia.track02_path))) {
                payloadPath = cueMedia.track02_path;
            }
            if (!m12_file_md5_hex(payloadPath, md5)) {
                return 0;
            }
        }
        versionIndex = m12_theron_version_index_for_md5(md5);
        if (versionIndex < 0) {
            return 0;
        }
        if (!m12_derive_theron_runtime_root_for_file(requestedDataDir, runtimeRoot)) {
            return 0;
        }
        /* A direct CUE is a package manifest, not the runtime payload.  The
         * MD5 above is deliberately over its declared Track 02 member, so the
         * matched path must name that same member for cache materialization,
         * boot and later CUE/CDDA provenance recovery. */
        m12_copy_string(matchedPath, M12_ASSET_DATA_DIR_CAPACITY, payloadPath);
        m12_copy_string(matchedMd5, M12_ASSET_MD5_CAPACITY, md5);
        if (outVersionIndex) {
            *outVersionIndex = versionIndex;
        }
        return 1;
    }
    if (!m12_path_is_theron_specific_dir(requestedDataDir)) {
        return 0;
    }
    {
        /* Fast candidate pass: check the canonical loose-file Track 02 names
         * in the requested directory before falling back to the recursive
         * container scan. Solid multi-hundred-megabyte archives on external
         * media can take longer than the runtime screenshot readiness timeout
         * to decompress, while the raw BIN/ISO files they contain are already
         * present as ordinary files. */
        char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY];
        size_t matchedRootIndex;
        memset(roots, 0, sizeof(roots));
        m12_copy_string(roots[0], M12_ASSET_DATA_DIR_CAPACITY, requestedDataDir);
        for (i = 0U; i < sizeof(g_theronVersions) / sizeof(g_theronVersions[0]); ++i) {
            if (m12_try_match_version_fast_candidates(roots,
                                                      1U,
                                                      &g_theronVersions[i],
                                                      matchedPath,
                                                      matchedMd5,
                                                      &matchedRootIndex)) {
                m12_copy_string(runtimeRoot,
                                M12_ASSET_DATA_DIR_CAPACITY,
                                requestedDataDir);
                if (outVersionIndex) {
                    *outVersionIndex = (int)i;
                }
                return 1;
            }
        }
    }
    for (i = 0U; i < sizeof(g_theronVersions) / sizeof(g_theronVersions[0]); ++i) {
        if (m12_try_match_version(requestedDataDir,
                                  &g_theronVersions[i],
                                  matchedPath,
                                  matchedMd5)) {
            m12_copy_string(runtimeRoot,
                            M12_ASSET_DATA_DIR_CAPACITY,
                            requestedDataDir);
            if (outVersionIndex) {
                *outVersionIndex = (int)i;
            }
            return 1;
        }
    }
    return 0;
}

static int m12_try_match_direct_nexus_request(
    const char* requestedDataDir,
    char matchedPath[M12_ASSET_DATA_DIR_CAPACITY],
    char matchedMd5[M12_ASSET_MD5_CAPACITY],
    char runtimeRoot[M12_ASSET_DATA_DIR_CAPACITY],
    int* outVersionIndex) {
    char scanRoot[M12_ASSET_DATA_DIR_CAPACITY];
    char fastRoots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY];
    const char* requestedExtension;
    int explicitCueRequest;
    int explicitIsoRequest;
    size_t matchedRootIndex;
    size_t i;
    if (outVersionIndex) {
        *outVersionIndex = -1;
    }
    if (!requestedDataDir || requestedDataDir[0] == '\0') {
        return 0;
    }
    requestedExtension = strrchr(requestedDataDir, '.');
    explicitCueRequest = FSP_FileExists(requestedDataDir) &&
        m12_ascii_equals_ignore_case(requestedExtension, ".cue");
    explicitIsoRequest = FSP_FileExists(requestedDataDir) &&
        m12_ascii_equals_ignore_case(requestedExtension, ".iso");
    if (explicitCueRequest) {
        int versionIndex = -1;
        if (!m12_nexus_resolve_cue_profile(requestedDataDir, &versionIndex,
                                            matchedMd5) ||
            versionIndex < 0) {
            return 0;
        }
        m12_copy_string(matchedPath, M12_ASSET_DATA_DIR_CAPACITY,
                        requestedDataDir);
        m12_copy_string(runtimeRoot, M12_ASSET_DATA_DIR_CAPACITY,
                        requestedDataDir);
        if (outVersionIndex) *outVersionIndex = versionIndex;
        return 1;
    }
    if (FSP_FileExists(requestedDataDir)) {
        char md5[M12_ASSET_MD5_CAPACITY];
        int versionIndex = -1;
        if (m12_file_md5_hex(requestedDataDir, md5)) {
            versionIndex = m12_nexus_version_index_for_md5(md5);
            if (versionIndex >= 0) {
                /* An explicitly selected Nexus ZIP is the media owner.  Do
                 * not replace it with its parent directory: doing so lets a
                 * nearby loose CUE/BIN win at runtime and breaks the promise
                 * that archive-backed launch reads the original ZIP only. */
                if (m12_path_tail_equals(requestedDataDir, ".zip") ||
                    m12_path_tail_equals(requestedDataDir, ".ZIP")) {
                    m12_copy_string(runtimeRoot,
                                    M12_ASSET_DATA_DIR_CAPACITY,
                                    requestedDataDir);
                } else if (!FSP_ParentDir(runtimeRoot,
                                          M12_ASSET_DATA_DIR_CAPACITY,
                                          requestedDataDir)) {
                    m12_copy_string(runtimeRoot,
                                    M12_ASSET_DATA_DIR_CAPACITY,
                                    ".");
                }
                m12_copy_string(matchedPath,
                                M12_ASSET_DATA_DIR_CAPACITY,
                                requestedDataDir);
                m12_copy_string(matchedMd5,
                                M12_ASSET_MD5_CAPACITY,
                                md5);
                if (outVersionIndex) {
                    *outVersionIndex = versionIndex;
                }
                return 1;
            }
            /* An explicit ISO without a known full-image digest is unknown;
             * do not silently substitute extracted siblings or another disc. */
            if (explicitIsoRequest) return 0;
        }
        if (!FSP_ParentDir(scanRoot, sizeof(scanRoot), requestedDataDir)) {
            m12_copy_string(scanRoot, sizeof(scanRoot), ".");
        }
    } else if (m12_path_is_nexus_specific_dir(requestedDataDir)) {
        m12_copy_string(scanRoot, sizeof(scanRoot), requestedDataDir);
    } else {
        return 0;
    }
    /* A selected directory or extracted DM.BIN belongs to its complete local
     * tree. Use its regional fingerprint before considering sibling images;
     * if the owner exists but its region is incomplete or contradictory,
     * leave the direct request unresolved instead of relabeling it from a
     * neighboring ISO. Explicit CUE requests retain their existing path. */
    if (m12_nexus_has_extracted_owner(scanRoot)) {
        int versionIndex = -1;
        if (!m12_nexus_resolve_extracted_profile(
                scanRoot, &versionIndex, matchedPath, matchedMd5)) {
            return 0;
        }
        m12_copy_string(runtimeRoot, M12_ASSET_DATA_DIR_CAPACITY, scanRoot);
        if (outVersionIndex) *outVersionIndex = versionIndex;
        return 1;
    }
    /* Prefer canonical loose Saturn images in the explicitly selected Nexus
     * directory.  The same directory can retain an archival .7z alongside
     * already extracted English/French ISOs; recursive matching must not
     * inspect that solid archive before it reaches the ready-to-use image.
     * Hashes still decide admission, and the shared cache invalidates when
     * the file's mtime or size changes. */
    memset(fastRoots, 0, sizeof(fastRoots));
    m12_copy_string(fastRoots[0], sizeof(fastRoots[0]), scanRoot);
    for (i = 3U; i < 5U; ++i) {
        if (m12_try_match_version_fast_candidates(fastRoots, 1U,
                                                  &g_nexusVersions[i],
                                                  matchedPath, matchedMd5,
                                                  &matchedRootIndex)) {
            m12_copy_string(runtimeRoot, M12_ASSET_DATA_DIR_CAPACITY, scanRoot);
            if (outVersionIndex) *outVersionIndex = (int)i;
            return 1;
        }
    }
    /* Prefer the exact fan-translation container before looking for the
     * shared inner DM.BIN marker.  The English/French discs intentionally
     * retain the retail executable, so a generic DM.BIN lookup otherwise
     * mislabels the selected ISO as Japanese. */
    for (i = 3U; i < 5U; ++i) {
        if (m12_try_match_version(scanRoot,
                                  &g_nexusVersions[i],
                                  matchedPath,
                                  matchedMd5)) {
            m12_copy_string(runtimeRoot,
                            M12_ASSET_DATA_DIR_CAPACITY,
                            scanRoot);
            if (outVersionIndex) {
                *outVersionIndex = (int)i;
            }
            return 1;
        }
    }
    /* Exact EN/FR container hashes above remain stronger evidence when a
     * loose regional image is present. Otherwise, admit extracted Saturn
     * resources only when RLOWFIX and at least two localized members agree. */
    {
        int versionIndex = -1;
        if (m12_nexus_resolve_extracted_profile(
                scanRoot, &versionIndex, matchedPath, matchedMd5)) {
            m12_copy_string(runtimeRoot, M12_ASSET_DATA_DIR_CAPACITY,
                            scanRoot);
            if (outVersionIndex) *outVersionIndex = versionIndex;
            return 1;
        }
    }
    for (i = 0U; i < sizeof(g_nexusVersions) / sizeof(g_nexusVersions[0]); ++i) {
        if (m12_try_match_version(scanRoot,
                                  &g_nexusVersions[i],
                                  matchedPath,
                                  matchedMd5)) {
            m12_copy_string(runtimeRoot,
                            M12_ASSET_DATA_DIR_CAPACITY,
                            scanRoot);
            if (outVersionIndex) {
                *outVersionIndex = (int)i;
            }
            return 1;
        }
    }
    /* Preserve the existing source precedence when a complete ISO or
     * extracted owner shares a directory with a CUE/BIN set. The menu scan
     * also keeps the earlier ISO catalogue row as its selected source. */
    {
        int cueVersionIndex = -1;
        char cuePath[M12_ASSET_DATA_DIR_CAPACITY];
        char cueMd5[M12_ASSET_MD5_CAPACITY];
        if (m12_nexus_unique_cue_source_in_directory(
                scanRoot, cuePath, cueMd5, &cueVersionIndex)) {
            m12_copy_string(matchedPath, M12_ASSET_DATA_DIR_CAPACITY, cuePath);
            m12_copy_string(matchedMd5, M12_ASSET_MD5_CAPACITY, cueMd5);
            m12_copy_string(runtimeRoot, M12_ASSET_DATA_DIR_CAPACITY, cuePath);
            if (outVersionIndex) *outVersionIndex = cueVersionIndex;
            return 1;
        }
    }
    return 0;
}

/* The launcher scans a directory before the Nexus engine is constructed. A
 * directory containing only the authentic multi-disc 7z therefore needs an
 * explicit Nexus admission path: the generic hash walker cannot see an ISO
 * nested in a solid external archive. Read the named English ISO member into
 * memory, validate its real ISO9660/Nexus tree, and retain the archive member
 * as the runtime source. The archive itself is never rewritten. */
static int m12_admit_nexus_7z_directory_source(
    M12_AssetStatus* status,
    int gameIndex,
    const char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
    size_t rootCount) {
    static const char archiveName[] =
        "Dungeon Master Nexus for Sega Saturn Japanese, English and French.7z";
    static const char isoMember[] = "Dungeon Master Nexus (English).iso";
    static const char archiveMd5[] = "cf158b32f342c168fc570d36a0f1c637";
    size_t rootIndex;
    int versionIndex;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT ||
        strcmp(g_games[gameIndex].gameId, "nexus") != 0) {
        return 0;
    }
    versionIndex = m12_nexus_version_index_for_md5(archiveMd5);
    if (versionIndex < 0) {
        return 0;
    }
    for (rootIndex = 0U; rootIndex < rootCount; ++rootIndex) {
        char archivePath[M12_ASSET_DATA_DIR_CAPACITY];
        char virtualPath[M12_ASSET_DATA_DIR_CAPACITY];
        uint8_t *isoBytes = NULL;
        size_t isoSize = 0U;
        Nexus_ISOReader iso;
        if (snprintf(archivePath, sizeof(archivePath), "%s/%s",
                     roots[rootIndex], archiveName) >= (int)sizeof(archivePath) ||
            !FSP_FileExists(archivePath) ||
            snprintf(virtualPath, sizeof(virtualPath), "%s::%s",
                     archivePath, isoMember) >= (int)sizeof(virtualPath) ||
            asset_read_path_alloc(virtualPath, &isoBytes, &isoSize) == 0) {
            free(isoBytes);
            continue;
        }
        memset(&iso, 0, sizeof(iso));
        if (nexus_iso_open_memory(&iso, isoBytes, isoSize, virtualPath) < 0 ||
            !nexus_iso_is_nexus(&iso)) {
            nexus_iso_close(&iso);
            continue;
        }
        nexus_iso_close(&iso);
        status->versions[gameIndex][versionIndex].matched = 1;
        m12_copy_string(status->versions[gameIndex][versionIndex].matchedPath,
                        sizeof(status->versions[gameIndex][versionIndex].matchedPath),
                        virtualPath);
        m12_copy_string(status->versions[gameIndex][versionIndex].matchedMd5,
                        sizeof(status->versions[gameIndex][versionIndex].matchedMd5),
                        archiveMd5);
        m12_copy_string(status->runtimeDataDirs[gameIndex],
                        sizeof(status->runtimeDataDirs[gameIndex]),
                        archivePath);
        return 1;
    }
    return 0;
}

/* Native directory receipts bind TMENU and EDM/JDM to the same owner as
 * selected graphics. Keep DATA/JDATA stripping independent of AUTOEXEC so
 * an incomplete first copy cannot redirect validation to a sibling. */
static int m12_dm1_towns_loose_launcher_ready(const char* graphics,
                                               int japanese,
                                               char startupRoot[M12_ASSET_DATA_DIR_CAPACITY]) {
    char dataRoot[M12_ASSET_DATA_DIR_CAPACITY];
    DM1_V1_FmtownsStartupReceipt receipt;
    startupRoot[0] = '\0';
    if (!graphics || strstr(graphics, "::") ||
        !FSP_ParentDir(dataRoot, sizeof(dataRoot), graphics)) return 0;
    if (m12_ascii_equals_ignore_case(m12_path_leaf(dataRoot), "DATA") ||
        m12_ascii_equals_ignore_case(m12_path_leaf(dataRoot), "JDATA")) {
        if (!FSP_ParentDir(startupRoot, M12_ASSET_DATA_DIR_CAPACITY, dataRoot)) return 0;
    } else {
        m12_copy_string(startupRoot, M12_ASSET_DATA_DIR_CAPACITY, dataRoot);
    }
    return dm1_v1_fmtowns_startup_receipt_from_directory(startupRoot, japanese, &receipt) &&
        dm1_v1_fmtowns_startup_receipt_is_native(&receipt);
}

static int m12_dm1_towns_loose_dungeon_ready(const char* graphics, int japanese) {
    char parent[FSP_PATH_MAX], dungeon[FSP_PATH_MAX];
    return graphics && !strstr(graphics, "::") &&
        FSP_ParentDir(parent, sizeof(parent), graphics) &&
        FSP_FindUniqueFileIgnoreCase(parent, "DUNGEON.DAT", dungeon, sizeof(dungeon)) == 1 &&
        asset_file_matches_md5(dungeon, japanese
            ? "fe098f70ce83cfe3f2333565093daf35"
            : "3dc0a932d0e0adfe59878f07c51700c5");
}

static void m12_fill_game_versions(M12_AssetStatus* status,
                                   int gameIndex,
                                   const char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
                                   size_t rootCount,
                                   int* dataDirResolvedToMatchedRoot,
                                   int userExplicitDataDir,
                                   int looseFilesOnly) {
    size_t i;
    size_t rootIndex;
    int matchedAny;
    const M12_GameVersionSpec* gameSpec;
    char rootMatchedPaths[M12_SEARCH_ROOT_COUNT][M12_ASSET_MAX_VERSIONS_PER_GAME][ASSET_PATH_MAX];
    int rootMatched[M12_SEARCH_ROOT_COUNT][M12_ASSET_MAX_VERSIONS_PER_GAME];
    M12_AssetVersionStatus retainedFmtowns[M12_ASSET_MAX_VERSIONS_PER_GAME];
    int retainFmtowns = 0;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT) {
        return;
    }
    gameSpec = &g_games[gameIndex];
    /* The CSB FM Towns admission has already opened the selected original
     * CD image and verified both CDATA/CJDATA pairs.  This generic pass
     * normally clears every version row before matching loose/hash files;
     * retain those verified rows so it does not unpack the same 430 MiB
     * archive a second time.  ReDMCSB COMPILE.H owns F31E/F31J as distinct
     * programs, so only those exact platform rows may survive this pass.  The
     * generic inventory still walks containers: otherwise an admitted FM
     * Towns ZIP would incorrectly suppress sibling Atari/Amiga archives in
     * the same selected data root. */
    if (looseFilesOnly && strcmp(gameSpec->gameId, "csb") == 0) {
        memcpy(retainedFmtowns, status->versions[gameIndex],
               sizeof(retainedFmtowns));
        retainFmtowns = 1;
    }
    for (i = 0U; i < gameSpec->versionCount; ++i) {
        M12_AssetVersionStatus* version = &status->versions[gameIndex][i];
        const M12_VersionSpec* spec = &gameSpec->versions[i];
        memset(version, 0, sizeof(*version));
        version->gameId = spec->gameId;
        version->versionId = spec->versionId;
        version->label = spec->label;
        version->shortLabel = spec->shortLabel;
    }
    memset(rootMatchedPaths, 0, sizeof(rootMatchedPaths));
    memset(rootMatched, 0, sizeof(rootMatched));
    for (i = 0U; i < gameSpec->versionCount; ++i) {
        size_t fastRootIndex = rootCount;
        char fastPath[M12_ASSET_DATA_DIR_CAPACITY];
        char fastMd5[M12_ASSET_MD5_CAPACITY];
        if (i >= M12_ASSET_MAX_VERSIONS_PER_GAME) {
            break;
        }
        fastPath[0] = '\0';
        fastMd5[0] = '\0';
        if (m12_try_match_version_fast_candidates(roots,
                                                  rootCount,
                                                  &gameSpec->versions[i],
                                                  fastPath,
                                                  fastMd5,
                                                  &fastRootIndex) &&
            fastRootIndex < rootCount) {
            m12_copy_string(rootMatchedPaths[fastRootIndex][i],
                            sizeof(rootMatchedPaths[fastRootIndex][i]),
                            fastPath);
            rootMatched[fastRootIndex][i] = 1;
        }
    }
    /* Fast candidates seed the preferred launch path, but they are not an
     * inventory result.  A single data root can contain multiple
     * authenticated CSB editions, such as PC/Amiga files alongside a nested
     * Atari ST .7z.  Keep scanning every root so --scan-data reports each
     * verified profile instead of stopping at the first fast-path hit. */
    for (rootIndex = 0U; rootIndex < rootCount; ++rootIndex) {
        const char* md5List[M12_ASSET_MAX_VERSIONS_PER_GAME + 1U];
        size_t md5Index;
        size_t md5Count;
        for (md5Index = 0U;
             md5Index < gameSpec->versionCount &&
             md5Index < M12_ASSET_MAX_VERSIONS_PER_GAME;
             ++md5Index) {
            md5List[md5Index] = m12_effective_version_md5(&gameSpec->versions[md5Index]);
        }
        md5Count = md5Index;
        md5List[md5Index] = NULL;
#ifdef FIRESTAFF_ASSET_STATUS_TESTING
        g_m12ScanMetrics.versionHashLookups++;
#endif
        (void)asset_find_all_by_md5_list(roots[rootIndex],
                                          md5List,
                                          rootMatchedPaths[rootIndex],
                                          rootMatched[rootIndex],
                                          (int)md5Count,
                                          32);
    }
    if (strcmp(gameSpec->gameId, "nexus") == 0) {
        for (rootIndex = 0U; rootIndex < rootCount; ++rootIndex) {
            char extractedRoot[M12_ASSET_DATA_DIR_CAPACITY];
            char regionPath[M12_ASSET_DATA_DIR_CAPACITY];
            char regionMd5[M12_ASSET_MD5_CAPACITY];
            int profileIndex = -1;
            int preferredImageIndex = -1;
            size_t versionIndex;
            if (!m12_nexus_find_extracted_owner_root(
                    roots[rootIndex], extractedRoot)) {
                continue;
            }
            if (m12_nexus_resolve_extracted_profile(
                    extractedRoot, &profileIndex,
                    regionPath, regionMd5)) {
                const char* profileId = g_nexusVersions[profileIndex].versionId;
                const char* imageId = NULL;
                if (strcmp(profileId, "nexus-saturn-jp") == 0) {
                    imageId = "nexus";
                } else if (strcmp(profileId, "nexus-saturn-en-extracted") == 0) {
                    imageId = "nexus-saturn-en-fan-v2";
                } else if (strcmp(profileId, "nexus-saturn-fr-extracted") == 0) {
                    imageId = "nexus-saturn-fr-fan";
                }
                preferredImageIndex = m12_nexus_extracted_profile_index(imageId);
            }
            /* The engine's source order prefers this extracted owner. Keep a
             * sibling full-image row only when its region agrees; an unknown
             * or conflicting tree owns no EN/FR/JP image profile. */
            for (versionIndex = 0U;
                 versionIndex < sizeof(g_nexusVersions) / sizeof(g_nexusVersions[0]);
                 ++versionIndex) {
                const char* id = g_nexusVersions[versionIndex].versionId;
                int isFullImageProfile = id &&
                    (strcmp(id, "nexus") == 0 ||
                     strcmp(id, "nexus-saturn-en-fan-v2") == 0 ||
                     strcmp(id, "nexus-saturn-fr-fan") == 0);
                if (isFullImageProfile &&
                    (int)versionIndex != preferredImageIndex) {
                    rootMatched[rootIndex][versionIndex] = 0;
                    rootMatchedPaths[rootIndex][versionIndex][0] = '\0';
                }
            }
        }
    }
#ifndef FIRESTAFF_ASSET_STATUS_TESTING
    if (strcmp(gameSpec->gameId, "dm2") == 0) {
        /* Repeated original graphics may include an incomplete first copy.
         * Select a complete same-directory pair before publishing its row. */
        for (rootIndex = 0U; rootIndex < rootCount; ++rootIndex) {
            for (i = 0U; i < gameSpec->versionCount; ++i) {
                char graphics[512], dungeon[512];
                int found = dm2_v1_boot_find_loose_pair(roots[rootIndex],
                    m12_effective_version_md5(&gameSpec->versions[i]), 32,
                    graphics, dungeon);
                if (found == 1) {
                    m12_copy_string(rootMatchedPaths[rootIndex][i],
                                    sizeof(rootMatchedPaths[rootIndex][i]), graphics);
                    rootMatched[rootIndex][i] = 1;
                /* A loose hash match with no same-directory dungeon is still
                 * useful intake evidence. Keep it for the required-file
                 * report; that pass binds DUNGEON.DAT to this graphics owner
                 * and keeps the incomplete game unavailable. */
                } else if (found < 0 || (found != 0 && rootMatched[rootIndex][i] &&
                           !m12_path_is_virtual_asset(rootMatchedPaths[rootIndex][i]))) {
                    rootMatched[rootIndex][i] = 0;
                    rootMatchedPaths[rootIndex][i][0] = '\0';
                }
                if (found < 0) {
                    fprintf(stderr, "firestaff: media-discovery-incomplete game=dm2 path=%s reason=%s\n",
                            roots[rootIndex], found == -2 ? "candidate-limit" : "allocation");
                }
            }
        }
    }
#endif
    if (strcmp(gameSpec->gameId, "dm1") == 0) {
        for (rootIndex = 0U; rootIndex < rootCount; ++rootIndex) {
            for (i = 0U; i < gameSpec->versionCount; ++i) {
                const char* md5 = m12_effective_version_md5(&gameSpec->versions[i]);
                char (*candidates)[ASSET_PATH_MAX];
                char dungeon[ASSET_PATH_MAX];
                int count, candidate, found = 0;
                if (!m12_dm1_loose_dungeon_md5(md5) || !rootMatched[rootIndex][i]) continue;
                /* Keep a complete discovered owner. Enumerate duplicates only
                 * when its own world/startup companions cannot launch. */
                if (m12_dm1_complete_default_owner(rootMatchedPaths[rootIndex][i], md5, dungeon, status->dm1DungeonLanguage))
                    continue;
                candidates = calloc(256U, sizeof(*candidates));
                count = candidates ? asset_collect_paths_by_md5(
                    roots[rootIndex], md5, candidates, 256U, 32) : -1;
                for (candidate = 0; candidate < count; ++candidate) {
                    if (m12_dm1_complete_default_owner(candidates[candidate], md5, dungeon, status->dm1DungeonLanguage)) {
                        m12_copy_string(rootMatchedPaths[rootIndex][i],
                            sizeof(rootMatchedPaths[rootIndex][i]), candidates[candidate]);
                        rootMatched[rootIndex][i] = found = 1;
                        break;
                    }
                }
                free(candidates);
                /* Keep the hash-verified graphics candidate when no
                 * complete same-directory owner exists. The required-file
                 * pass binds DUNGEON.DAT to this owner and blocks launch, but
                 * retaining the graphics receipt lets the launcher identify
                 * the edition and report the file that is actually missing. */
                if (count < 0) fprintf(stderr,
                    "firestaff: media-discovery-incomplete game=dm1 path=%s reason=%s\n",
                    roots[rootIndex], count == -2 ? "candidate-limit" : "allocation");
            }
        }
    }
    if (strcmp(gameSpec->gameId, "dm1") == 0) {
        for (i = 0U; i < gameSpec->versionCount; ++i) {
            const char* id = gameSpec->versions[i].versionId;
            int readyRoots[M12_SEARCH_ROOT_COUNT] = {0};
            int anyReady = 0;
            if (strcmp(id, "fmtowns-en") != 0 && strcmp(id, "fmtowns-ja") != 0) continue;
            for (rootIndex = 0U; rootIndex < rootCount; ++rootIndex) {
                char startupRoot[M12_ASSET_DATA_DIR_CAPACITY];
                char (*candidates)[ASSET_PATH_MAX];
                int count, candidate;
                if (!rootMatched[rootIndex][i]) continue;
                if (m12_path_is_virtual_asset(rootMatchedPaths[rootIndex][i])) {
                    readyRoots[rootIndex] = anyReady = 1;
                    continue;
                }
                if (m12_dm1_towns_loose_launcher_ready(rootMatchedPaths[rootIndex][i],
                        strcmp(id, "fmtowns-ja") == 0, startupRoot) &&
                    m12_dm1_towns_loose_dungeon_ready(rootMatchedPaths[rootIndex][i],
                        strcmp(id, "fmtowns-ja") == 0)) {
                    readyRoots[rootIndex] = anyReady = 1;
                    continue;
                }
                candidates = calloc(256U, sizeof(*candidates));
                count = candidates ? asset_collect_files_by_md5(roots[rootIndex],
                    m12_effective_version_md5(&gameSpec->versions[i]), candidates, 256U, 32) : -1;
                for (candidate = 0; candidate < count; ++candidate) {
                    if (m12_dm1_towns_loose_launcher_ready(candidates[candidate],
                            strcmp(id, "fmtowns-ja") == 0, startupRoot) &&
                        m12_dm1_towns_loose_dungeon_ready(candidates[candidate],
                            strcmp(id, "fmtowns-ja") == 0)) {
                        m12_copy_string(rootMatchedPaths[rootIndex][i],
                            sizeof(rootMatchedPaths[rootIndex][i]), candidates[candidate]);
                        readyRoots[rootIndex] = anyReady = 1;
                        break;
                    }
                }
                free(candidates);
                if (count < 0) fprintf(stderr,
                    "firestaff: media-discovery-incomplete game=dm1 path=%s reason=%s\n",
                    roots[rootIndex], count == -2 ? "candidate-limit" : "allocation");
            }
            /* Preserve an invalid row only when none can launch, so the
             * final availability pass retains missing-program diagnostics. */
            if (anyReady) {
                for (rootIndex = 0U; rootIndex < rootCount; ++rootIndex)
                    if (!readyRoots[rootIndex]) rootMatched[rootIndex][i] = 0;
            }
        }
    }
    matchedAny = 0;
    for (i = 0U; i < gameSpec->versionCount; ++i) {
        M12_AssetVersionStatus* version = &status->versions[gameIndex][i];
        const M12_VersionSpec* spec = &gameSpec->versions[i];
        const char* md5 = m12_effective_version_md5(spec);
        /* Shared GS graphics identifies neither executable edition nor owner. */
        if (strcmp(gameSpec->gameId, "dm1") == 0 &&
            spec->architecture == M12_ARCH_APPLE_IIGS) continue;
        if (!md5 || md5[0] == '\0') {
            continue;
        }
        /* This digest identifies only the authentic 149-sector empty suffix,
         * not a complete launch image. Native intake can combine it with the
         * exact verified prefix before campaign admission. */
        if (strcmp(gameSpec->gameId, "theron") == 0 &&
            strcmp(md5, "397039af02d50d15c70b74088eb8a1cb") == 0) {
            continue;
        }
        for (rootIndex = 0U; rootIndex < rootCount; ++rootIndex) {
            if (rootMatched[rootIndex][i]) {
                if (strcmp(gameSpec->gameId, "dm1") == 0 &&
                    spec->versionId &&
                    strcmp(spec->versionId, "pc34-multi") == 0 &&
                    !m12_dm1_pc34_multi_has_startup_media(
                        rootMatchedPaths[rootIndex][i])) {
                    continue;
                }
                if (strcmp(gameSpec->gameId, "dm1") == 0 &&
                    strcmp(md5, "7f9458e4a3972d06e649a6fa85a7f34b") == 0 &&
                    !m12_dm1_amiga36_package_ready(rootMatchedPaths[rootIndex][i], status->dm1DungeonLanguage)) continue;
                version->matched = 1;
                /* Preservation-only matches belong in the inventory but
                 * cannot make a game selectable without a launch route. */
                if (m12_version_is_launchable(gameSpec->gameId, spec)) {
                    matchedAny = 1;
                }
                m12_copy_string(version->matchedPath,
                                sizeof(version->matchedPath),
                                rootMatchedPaths[rootIndex][i]);
                m12_copy_string(version->matchedMd5,
                                sizeof(version->matchedMd5),
                                md5);
                if (m12_version_is_launchable(gameSpec->gameId, spec) &&
                    strcmp(gameSpec->gameId, "dm2") == 0 &&
                    !m12_path_is_virtual_asset(version->matchedPath)) {
                    /* The verified DM2 install is allowed to keep its own
                     * original layout.  In particular, a DOS install can
                     * place DATA/ below the selected data root.  Its boot
                     * loader resolves GRAPHICS.DAT/DUNGEON.DAT and the
                     * accompanying music from the directory that owns the
                     * authenticated graphics file; treating that ordinary
                     * directory as a cache input would both block launch and
                     * misclassify real loose files as archive media.
                     *
                     * Archive entries retain their virtual path and take the
                     * fail-closed in-memory route below.  No game data is
                     * copied or unpacked here. */
                    char dm2AssetDir[M12_ASSET_DATA_DIR_CAPACITY];
                    if (FSP_ParentDir(dm2AssetDir,
                                      sizeof(dm2AssetDir),
                                      version->matchedPath)) {
                        m12_copy_string(status->runtimeDataDirs[gameIndex],
                                        sizeof(status->runtimeDataDirs[gameIndex]),
                                        dm2AssetDir);
                    } else {
                        m12_copy_string(status->runtimeDataDirs[gameIndex],
                                        sizeof(status->runtimeDataDirs[gameIndex]),
                                        roots[rootIndex]);
                    }
                } else if (m12_version_is_launchable(gameSpec->gameId, spec)) {
                    m12_copy_string(status->runtimeDataDirs[gameIndex],
                                    sizeof(status->runtimeDataDirs[gameIndex]),
                                    roots[rootIndex]);
                }
                if (m12_version_is_launchable(gameSpec->gameId, spec) &&
                    dataDirResolvedToMatchedRoot && !*dataDirResolvedToMatchedRoot && !userExplicitDataDir) {
                    /* Runtime source path: when the saved/default data_dir is the
                     * preferred ~/.firestaff/originals but the verified PC34 files
                     * only exist in the legacy ~/.firestaff/data tree, launch must
                     * use the root that actually matched.  Otherwise TITLE and
                     * GRAPHICS.DAT-backed startup animation code is present but
                     * starved of assets at runtime.
                     *
                     * Skipped when the user passed --data-dir explicitly: CLI scan
                     * must report the user-requested dir, not whatever fallback the
                     * legacy tree happens to provide. */
                    m12_copy_string(status->dataDir, sizeof(status->dataDir), roots[rootIndex]);
                    *dataDirResolvedToMatchedRoot = 1;
                }
                break;
            }
        }
    }

    /* The directory-wide scan cannot express a multi-file Nexus region
     * signature as one asset hash. Publish the extracted profile only after
     * the shared hash inventory, using the authenticated RLOWFIX plus two
     * agreeing localized resource hashes. Full-image rows above remain
     * available and retain their exact-container provenance. */
    if (strcmp(gameSpec->gameId, "nexus") == 0) {
        for (rootIndex = 0U; rootIndex < rootCount; ++rootIndex) {
            char extractedRoot[M12_ASSET_DATA_DIR_CAPACITY];
            char regionPath[M12_ASSET_DATA_DIR_CAPACITY];
            char regionMd5[M12_ASSET_MD5_CAPACITY];
            int regionVersionIndex = -1;
            M12_AssetVersionStatus* version;
            if (!m12_nexus_find_extracted_owner_root(
                    roots[rootIndex], extractedRoot)) {
                continue;
            }
            if (!m12_nexus_resolve_extracted_profile(
                    extractedRoot, &regionVersionIndex,
                    regionPath, regionMd5) ||
                regionVersionIndex < 0 ||
                regionVersionIndex >= (int)gameSpec->versionCount) {
                continue;
            }
            version = &status->versions[gameIndex][regionVersionIndex];
            if (version->matched) continue;
            version->matched = 1;
            m12_copy_string(version->matchedPath,
                            sizeof(version->matchedPath), regionPath);
            m12_copy_string(version->matchedMd5,
                            sizeof(version->matchedMd5), regionMd5);
            matchedAny = 1;
            m12_copy_string(status->runtimeDataDirs[gameIndex],
                            sizeof(status->runtimeDataDirs[gameIndex]),
                            extractedRoot);
            if (dataDirResolvedToMatchedRoot &&
                !*dataDirResolvedToMatchedRoot && !userExplicitDataDir) {
                m12_copy_string(status->dataDir, sizeof(status->dataDir),
                                extractedRoot);
                *dataDirResolvedToMatchedRoot = 1;
            }
            break;
        }
    }

    if (retainFmtowns) {
        for (i = 0U; i < gameSpec->versionCount; ++i) {
            const M12_AssetVersionStatus* retained = &retainedFmtowns[i];
            if (!retained->matched || !retained->versionId ||
                (strcmp(retained->versionId, "fmtowns-en") != 0 &&
                 strcmp(retained->versionId, "fmtowns-ja") != 0)) {
                continue;
            }
            status->versions[gameIndex][i] = *retained;
            matchedAny = 1;
        }
    }

    if (strcmp(gameSpec->gameId, "nexus") == 0) {
        /* A fan-translation ISO may contain the unchanged Japanese DM.BIN.
         * The exact container hash is the stronger identity. Extracted
         * profiles are admitted only by the multi-file regional fingerprint
         * above; DM.BIN alone is never a Japanese profile. */
        for (i = 0U; i < gameSpec->versionCount; ++i) {
            M12_AssetVersionStatus* version = &status->versions[gameIndex][i];
            if (!version->matched || !version->matchedPath[0] ||
                !m12_nexus_path_is_fan_translation_container(
                    version->matchedPath)) {
                continue;
            }
            if (version->versionId &&
                (strcmp(version->versionId, "nexus-saturn-jp") == 0 ||
                 strcmp(version->versionId, "nexus") == 0)) {
                memset(version, 0, sizeof(*version));
                version->gameId = gameSpec->versions[i].gameId;
                version->versionId = gameSpec->versions[i].versionId;
                version->label = gameSpec->versions[i].label;
                version->shortLabel = gameSpec->versions[i].shortLabel;
            }
        }
    }

    if (strcmp(gameSpec->gameId, "dm1") == 0) {
        status->dm1Available = matchedAny;
    } else if (strcmp(gameSpec->gameId, "csb") == 0) {
        status->csbAvailable = matchedAny;
    } else if (strcmp(gameSpec->gameId, "dm2") == 0) {
        status->dm2Available = matchedAny;
    } else if (strcmp(gameSpec->gameId, "nexus") == 0) {
        status->nexusAvailable = matchedAny;
    } else if (strcmp(gameSpec->gameId, "theron") == 0) {
        status->theronAvailable = matchedAny;
    }
}

/* An explicitly selected Atari disk image is a source owner in its own
 * right. The ordinary selected-game scan uses the image's parent as a search
 * root so it can find loose companions, but that loses the user's platform
 * choice when another CSB edition is beside it. Query the native hash scanner
 * against the selected image or preservation ZIP itself: it traverses
 * ST/STX/MSA and ZIP-contained disk contents in RAM and returns a virtual
 * member path, never an extracted replacement. */
static int m12_admit_explicit_csb_atari_image(M12_AssetStatus* status,
                                              int gameIndex,
                                              const char* requestedPath) {
    const char* extension;
    size_t i;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT ||
        !requestedPath || !FSP_FileExists(requestedPath) ||
        FSP_DirExists(requestedPath) ||
        strcmp(g_games[gameIndex].gameId, "csb") != 0) {
        return 0;
    }
    extension = strrchr(requestedPath, '.');
    if (!extension ||
        !(strcmp(extension, ".st") == 0 || strcmp(extension, ".ST") == 0 ||
          strcmp(extension, ".stx") == 0 || strcmp(extension, ".STX") == 0 ||
          strcmp(extension, ".msa") == 0 || strcmp(extension, ".MSA") == 0 ||
          strcmp(extension, ".zip") == 0 || strcmp(extension, ".ZIP") == 0)) {
        return 0;
    }
    for (i = 0U; i < g_games[gameIndex].versionCount; ++i) {
        const M12_VersionSpec* spec = &g_games[gameIndex].versions[i];
        M12_AssetVersionStatus* version = &status->versions[gameIndex][i];
        char matchedPath[M12_ASSET_DATA_DIR_CAPACITY];
        if (spec->architecture != M12_ARCH_ATARI_ST ||
            !spec->md5 || !spec->md5[0] ||
            !asset_find_by_md5(requestedPath, spec->md5, matchedPath,
                               (int)sizeof(matchedPath), 0)) {
            continue;
        }
        version->matched = 1;
        m12_copy_string(version->matchedPath, sizeof(version->matchedPath),
                        matchedPath);
        m12_copy_string(version->matchedMd5, sizeof(version->matchedMd5),
                        spec->md5);
        m12_copy_string(status->runtimeDataDirs[gameIndex],
                        sizeof(status->runtimeDataDirs[gameIndex]),
                        requestedPath);
        status->csbAvailable = 1;
        return 1;
    }
    return 0;
}

/* Atari ST CSB keeps GRAPHICS.DAT and DUNGEON.DAT together in the selected
 * original disk image. The generic required-file walk can see the former
 * through an STX member but does not reliably resolve its sibling. Bind the
 * required pair to that exact image and accept only a catalogued dungeon
 * digest; never borrow a same-named file from another platform/edition. */
static void m12_publish_csb_atari_required_files(M12_AssetStatus* status,
                                                 int gameIndex) {
    const M12_AssetVersionStatus* version;
    const M12_RequiredFileSpec* dungeonSpec = NULL;
    const char* separator;
    const char* hashes;
    char dungeonPath[M12_ASSET_DATA_DIR_CAPACITY];
    char selectedHash[M12_ASSET_MD5_CAPACITY] = {0};
    size_t requiredIndex, specIndex;
    int versionIndexForOwner;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT ||
        strcmp(g_games[gameIndex].gameId, "csb") != 0) return;
    versionIndexForOwner = M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
        status, "csb", M12_ARCH_AUTO);
    if (versionIndexForOwner < 0) return;
    version = &status->versions[gameIndex][versionIndexForOwner];
    if (!version->matched || !version->versionId ||
        !version->matchedPath[0] ||
        g_csbVersions[versionIndexForOwner].architecture != M12_ARCH_ATARI_ST) {
        return;
    }
    separator = strstr(version->matchedPath, "::");
    if (!separator || strlen(version->matchedPath) < strlen("GRAPHICS.DAT") ||
        strncmp(version->matchedPath + strlen(version->matchedPath) -
                    strlen("GRAPHICS.DAT"), "GRAPHICS.DAT",
                strlen("GRAPHICS.DAT")) != 0) return;
    if (snprintf(dungeonPath, sizeof(dungeonPath), "%.*sDUNGEON.DAT",
                 (int)(strlen(version->matchedPath) - strlen("GRAPHICS.DAT")),
                 version->matchedPath) >= (int)sizeof(dungeonPath)) return;
    for (specIndex = 0U; g_requiredFiles[specIndex].gameId; ++specIndex) {
        if (strcmp(g_requiredFiles[specIndex].gameId, "csb") == 0 &&
            strcmp(g_requiredFiles[specIndex].roleId, "dungeon") == 0) {
            dungeonSpec = &g_requiredFiles[specIndex];
            break;
        }
    }
    hashes = m12_effective_required_md5(dungeonSpec);
    while (hashes && hashes[0]) {
        char candidateHash[M12_ASSET_MD5_CAPACITY];
        size_t hashLength = strcspn(hashes, ";");
        if (hashLength == 32U) {
            memcpy(candidateHash, hashes, 32U);
            candidateHash[32] = '\0';
            if (asset_file_matches_md5(dungeonPath, candidateHash)) {
                m12_copy_string(selectedHash, sizeof(selectedHash), candidateHash);
                break;
            }
        }
        hashes += hashLength;
        if (hashes[0] == ';') ++hashes;
        else break;
    }
    if (!selectedHash[0]) return;
    for (requiredIndex = 0U;
         requiredIndex < status->requiredFileCounts[gameIndex];
         ++requiredIndex) {
        M12_AssetRequiredFileStatus* required =
            &status->requiredFiles[gameIndex][requiredIndex];
        const char* path = NULL;
        const char* hash = NULL;
        if (!required->roleId) continue;
        if (strcmp(required->roleId, "graphics") == 0) {
            path = version->matchedPath;
            hash = version->matchedMd5;
        } else if (strcmp(required->roleId, "dungeon") == 0) {
            path = dungeonPath;
            hash = selectedHash;
        } else {
            continue;
        }
        required->matched = 1;
        m12_copy_string(required->matchedPath, sizeof(required->matchedPath), path);
        m12_copy_string(required->sourcePath, sizeof(required->sourcePath), path);
        m12_copy_string(required->matchedHash, sizeof(required->matchedHash), hash);
    }
    status->csbAvailable = 1;
    status->originalFileCandidateFound = 1;
}

static int m12_csb_atari_version_already_matched(
    const M12_AssetStatus* status, int gameIndex) {
    size_t i;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT) {
        return 0;
    }
    for (i = 0U; i < g_games[gameIndex].versionCount; ++i) {
        if (g_games[gameIndex].versions[i].architecture == M12_ARCH_ATARI_ST &&
            status->versions[gameIndex][i].matched) {
            return 1;
        }
    }
    return 0;
}

static int m12_csb_zip_candidate_compare(const void* left, const void* right) {
    return strcmp((const char*)left, (const char*)right);
}

/* The generic batched hash inventory recognizes ordinary CSB payloads and
 * disk images, while the direct-file Atari admission also understands a
 * preservation ZIP that owns an STX disk. Reuse that exact authenticated
 * admission for ZIPs under the selected CSB leaf so the no-game picker can
 * discover the same real archive that --game csb accepts. */
static int m12_admit_csb_atari_directory_zips(
    M12_AssetStatus* status, int gameIndex,
    const char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
    size_t rootCount, M12_ScanProgressContext* progress) {
    M12_CsbFmtownsZipCandidates* candidates;
    size_t rootIndex;
    int admitted = 0;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT ||
        strcmp(g_games[gameIndex].gameId, "csb") != 0) {
        return 0;
    }
    if (m12_csb_atari_version_already_matched(status, gameIndex)) {
        return 1;
    }
    candidates = calloc(1u, sizeof(*candidates));
    if (!candidates) return 0;
    for (rootIndex = 0U; rootIndex < rootCount; ++rootIndex) {
        char csbRoot[M12_ASSET_DATA_DIR_CAPACITY];
        const char* candidateRoot = roots[rootIndex];
        if (FSP_DirExists(roots[rootIndex]) &&
            FSP_JoinPath(csbRoot, sizeof(csbRoot), roots[rootIndex], "csb") &&
            FSP_DirExists(csbRoot)) {
            candidateRoot = csbRoot;
        }
        if (m12_csb_fmtowns_collect_directory_zips(candidates,
                                                    candidateRoot,
                                                    progress) <= 0) {
            if (status->scanProgress.cancelRequested ||
                status->scanProgress.cancelled) {
                free(candidates);
                return 0;
            }
        }
    }
    qsort(candidates->paths, candidates->count,
          sizeof(candidates->paths[0]), m12_csb_zip_candidate_compare);
    for (rootIndex = 0U; rootIndex < candidates->count; ++rootIndex) {
        if (!m12_scan_progress_update(progress, "authenticating Atari ZIP",
                                      "csb", candidates->paths[rootIndex], 0)) {
            break;
        }
        if (m12_admit_explicit_csb_atari_image(
                status, gameIndex, candidates->paths[rootIndex])) {
            admitted = 1;
            break;
        }
    }
    free(candidates);
    return admitted;
}

/* A selected DM1 Atari disk/image archive owns its launch provenance.  Do
 * not let a broad parent scan replace that request with another edition:
 * asset_find_by_md5() traverses ST/STX/MSA and ZIP-contained disk images in
 * RAM, and the catalog digest remains the admission authority. */
static int m12_admit_explicit_dm1_atari_image(M12_AssetStatus* status,
                                              int gameIndex,
                                              const char* requestedPath) {
    const char* extension;
    size_t i;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT ||
        !requestedPath || !FSP_FileExists(requestedPath) ||
        FSP_DirExists(requestedPath) ||
        strcmp(g_games[gameIndex].gameId, "dm1") != 0) {
        return 0;
    }
    extension = strrchr(requestedPath, '.');
    if (!extension ||
        !(m12_ascii_equals_ignore_case(extension, ".st") ||
          m12_ascii_equals_ignore_case(extension, ".stx") ||
          m12_ascii_equals_ignore_case(extension, ".msa") ||
          m12_ascii_equals_ignore_case(extension, ".zip"))) {
        return 0;
    }
    for (i = 0U; i < g_games[gameIndex].versionCount; ++i) {
        const M12_VersionSpec* spec = &g_games[gameIndex].versions[i];
        M12_AssetVersionStatus* version = &status->versions[gameIndex][i];
        char matchedPath[M12_ASSET_DATA_DIR_CAPACITY];
        size_t requiredIndex;
        if (spec->architecture != M12_ARCH_ATARI_ST || !spec->md5 ||
            !spec->md5[0] ||
            !asset_find_by_md5(requestedPath, spec->md5, matchedPath,
                               (int)sizeof(matchedPath), 0)) {
            continue;
        }
        version->matched = 1;
        m12_copy_string(version->matchedPath, sizeof(version->matchedPath),
                        matchedPath);
        m12_copy_string(version->matchedMd5, sizeof(version->matchedMd5),
                        spec->md5);
        m12_copy_string(status->runtimeDataDirs[gameIndex],
                        sizeof(status->runtimeDataDirs[gameIndex]),
                        requestedPath);
        for (requiredIndex = 0U;
             requiredIndex < status->requiredFileCounts[gameIndex];
             ++requiredIndex) {
            M12_AssetRequiredFileStatus* required =
                &status->requiredFiles[gameIndex][requiredIndex];
            if (!required->roleId || strcmp(required->roleId, "graphics") != 0) {
                continue;
            }
            required->matched = 1;
            m12_copy_string(required->matchedPath, sizeof(required->matchedPath),
                            matchedPath);
            m12_copy_string(required->sourcePath, sizeof(required->sourcePath),
                            matchedPath);
            m12_copy_string(required->matchedHash, sizeof(required->matchedHash),
                            spec->md5);
            break;
        }
        status->dm1Available = 1;
        return 1;
    }
    return 0;
}

static int m12_csb_amiga31_startup_package_identity_ready(
    const char* graphicsPath, const char* versionId);

static void m12_admit_csb_amiga31_english_program_package(
    M12_AssetStatus* status, int gameIndex,
    const char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
    size_t rootCount, const char *requestedDataDir) {
    static const char *const ids[] = { "amiga31-en", "amiga35-en" };
    static const char *const hashes[] = {
        "21197b1d4994fd835c403d5a33dcac2b", "291e1bc6803e3dc4b974c60117ca5d68"
    };
    enum { LIMIT = 256 };
    char (*paths)[ASSET_PATH_MAX];
    size_t edition, rootIndex;
    int explicitFile = requestedDataDir && FSP_FileExists(requestedDataDir) &&
        !FSP_DirExists(requestedDataDir);
    if (!status || gameIndex < 0 || strcmp(g_games[gameIndex].gameId, "csb")) return;
    paths = calloc(LIMIT, sizeof(*paths));
    if (!paths) {
        fprintf(stderr, "firestaff: media-discovery-incomplete game=csb path=%s reason=allocation\n",
                rootCount ? roots[0] : status->dataDir);
        for (edition = 0u; edition < 2u; ++edition) {
            int index = M12_AssetStatus_FindVersionIndex("csb", ids[edition]);
            if (index >= 0) {
                M12_AssetVersionStatus *version = &status->versions[gameIndex][index];
                version->matched = 0;
                version->matchedPath[0] = version->matchedMd5[0] = '\0';
            }
        }
        return;
    }
    for (edition = 0u; edition < 2u; ++edition) {
        int versionIndex = M12_AssetStatus_FindVersionIndex("csb", ids[edition]);
        M12_AssetVersionStatus *version;
        int admitted = 0;
        if (versionIndex < 0) continue;
        version = &status->versions[gameIndex][versionIndex];
        /* Even a complete first match cannot prove that the candidate
         * census fits the bound. Enumerate before admitting it, so a large
         * directory cannot publish an arbitrary partial selection. */
        for (rootIndex = 0u; rootIndex < (explicitFile ? 1u : rootCount) && !admitted; ++rootIndex) {
            const char *root = explicitFile ? requestedDataDir : roots[rootIndex];
            int count = asset_collect_paths_by_md5(root, hashes[edition],
                                                   paths, LIMIT, 32);
            int candidate;
            /* Count both loose files and archive members before admitting
             * any owner. A single archive lookup cannot establish the bound. */
            if (count < 0) {
                fprintf(stderr, "firestaff: media-discovery-incomplete game=csb path=%s reason=%s\n",
                        root, count == -2 ? "candidate-limit" : "allocation");
                continue;
            }
            {
                for (candidate = 0; candidate < count; ++candidate) {
                    if (!csb_v1_amiga_english_package_ready(paths[candidate], ids[edition]) ||
                        (edition == 0u && !m12_csb_amiga31_startup_package_identity_ready(
                            paths[candidate], ids[edition]))) continue;
                    version->matched = admitted = 1;
                    m12_copy_string(version->matchedPath, sizeof(version->matchedPath), paths[candidate]);
                    m12_copy_string(version->matchedMd5, sizeof(version->matchedMd5), hashes[edition]);
                    break;
                }
            }
        }
        if (!admitted) {
            version->matched = 0;
            version->matchedPath[0] = '\0';
            version->matchedMd5[0] = '\0';
        }
    }
    free(paths);
}

/* CSB Amiga 3.1/3.3 shares PC34's GRAPHICS.DAT bytes. Greatstone's original
 * A31E disk catalogue instead identifies the executable presentation package
 * through TITL.DAT. Require both source files from the same outer/inner
 * container or AmigaDOS folder; an unrelated PC GRAPHICS.DAT or unpaired
 * title file is not an Amiga launch profile. */
static void m12_admit_csb_amiga31_title_package(
    M12_AssetStatus* status, int gameIndex,
    const char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
    size_t rootCount) {
    const char* const titleMd5 = "5b590ea3a6f5eed513b5678b01468ee4";
    const char* const graphicsMd5 = "61fbfd56887c94adc26888a9491c6611";
    int versionIndex;
    size_t rootIndex;
    if (!status || gameIndex < 0 ||
        strcmp(g_games[gameIndex].gameId, "csb") != 0) return;
    versionIndex = M12_AssetStatus_FindVersionIndex("csb", "amiga31-multi");
    if (versionIndex < 0) return;
    for (rootIndex = 0U; rootIndex < rootCount; ++rootIndex) {
        enum { M12_AMIGA31_TITLE_CANDIDATE_LIMIT = 256,
               M12_AMIGA31_TITLE_SCAN_LIMIT = M12_AMIGA31_TITLE_CANDIDATE_LIMIT + 1 };
        const char* titleHashes[M12_AMIGA31_TITLE_SCAN_LIMIT + 1U];
        char (*titlePaths)[ASSET_PATH_MAX];
        int *titleMatched;
        int titleIndex;
        titlePaths = calloc(M12_AMIGA31_TITLE_SCAN_LIMIT, sizeof(*titlePaths));
        titleMatched = calloc(M12_AMIGA31_TITLE_SCAN_LIMIT, sizeof(*titleMatched));
        if (!titlePaths || !titleMatched) {
            free(titlePaths);
            free(titleMatched);
            fprintf(stderr, "firestaff: media-discovery-incomplete game=csb path=%s reason=allocation\n",
                    roots[rootIndex]);
            continue;
        }
        for (titleIndex = 0; titleIndex < M12_AMIGA31_TITLE_SCAN_LIMIT;
             ++titleIndex) {
            titleHashes[titleIndex] = titleMd5;
        }
        titleHashes[M12_AMIGA31_TITLE_SCAN_LIMIT] = NULL;
        (void)asset_find_all_by_md5_list(
            roots[rootIndex], titleHashes, titlePaths, titleMatched,
            M12_AMIGA31_TITLE_SCAN_LIMIT, 32);
        if (titleMatched[M12_AMIGA31_TITLE_CANDIDATE_LIMIT]) {
            fprintf(stderr, "firestaff: media-discovery-incomplete game=csb path=%s reason=candidate-limit\n",
                    roots[rootIndex]);
            free(titlePaths);
            free(titleMatched);
            continue;
        }
        for (titleIndex = 0; titleIndex < M12_AMIGA31_TITLE_CANDIDATE_LIMIT;
             ++titleIndex) {
        const char* titlePath = titlePaths[titleIndex];
        const char* separator;
        const char* nextSeparator;
        /* Only virtual receipts use this length, but initialize it so the
         * path builder remains trivially safe if the branch is refactored. */
        size_t prefixLength = 0U;
        if (!titleMatched[titleIndex] || titlePath[0] == '\0') continue;
        if (m12_path_is_virtual_asset(titlePath)) {
            /* A nested ADF receipt is archive.7z::disk.adf::TITL.DAT.
             * Use the final virtual separator: strrchr(':') points at the
             * second colon and would reject every nested-disk title. */
            separator = strstr(titlePath, "::");
            if (!separator) continue;
            while ((nextSeparator = strstr(separator + 2, "::")) != NULL) {
                separator = nextSeparator;
            }
            if (separator == titlePath || separator[2] == '\0') continue;
            prefixLength = (size_t)(separator - titlePath) + 2U;
        }
        {
            /* AmigaDOS itself is case-insensitive, but an archive receipt is
             * case-preserving.  The retail A31E disk uses graphics.dat;
             * retain the PC spelling as a second valid source receipt. */
            static const char* const graphicsNames[] = {
                "graphics.dat", "Graphics.DAT", NULL
            };
            int nameIndex;
            for (nameIndex = 0; graphicsNames[nameIndex] != NULL; ++nameIndex) {
                char graphicsPath[ASSET_PATH_MAX];
                char md5[M12_ASSET_MD5_CAPACITY];
                if (m12_path_is_virtual_asset(titlePath)) {
                    if (snprintf(graphicsPath, sizeof(graphicsPath), "%.*s%s",
                                 (int)prefixLength, titlePath,
                                 graphicsNames[nameIndex]) >=
                        (int)sizeof(graphicsPath)) continue;
                } else {
                    char parent[M12_ASSET_DATA_DIR_CAPACITY];
                    if (!FSP_ParentDir(parent, sizeof(parent), titlePath) ||
                        FSP_FindUniqueFileIgnoreCase(parent, graphicsNames[nameIndex],
                            graphicsPath, sizeof(graphicsPath)) != 1) continue;
                }
                if (!m12_path_md5_hex(graphicsPath, md5) ||
                    strcmp(md5, graphicsMd5) != 0 ||
                    !m12_csb_amiga31_startup_package_identity_ready(
                        graphicsPath, "amiga31-multi")) {
                    continue;
                }
                status->versions[gameIndex][versionIndex].matched = 1;
                m12_copy_string(status->versions[gameIndex][versionIndex].matchedPath,
                                sizeof(status->versions[gameIndex][versionIndex].matchedPath),
                                graphicsPath);
                m12_copy_string(status->versions[gameIndex][versionIndex].matchedMd5,
                                sizeof(status->versions[gameIndex][versionIndex].matchedMd5),
                                graphicsMd5);
                free(titlePaths);
                free(titleMatched);
                return;
            }
        }
        }
        free(titlePaths);
        free(titleMatched);
    }
}

/* A31E and PC34 deliberately share the GRAPHICS.DAT digest.  The A31E
 * admission above proves the disk package with TITL.DAT, whereas the generic
 * hash inventory only sees the common graphics payload.  Do not present that
 * same verified Amiga disk as a second, fictitious PC34 installation.  When
 * another authenticated copy of the shared payload exists, retain it for the
 * PC row; otherwise leave that row unavailable.  This is package provenance,
 * not a filename or directory-name guess. */
static int m12_csb_graphics_has_amiga31_title(const char* graphicsPath) {
    static const char* const titleNames[] = {
        "TITL.DAT", "titl.dat", NULL
    };
    const char* const titleMd5 = "5b590ea3a6f5eed513b5678b01468ee4";
    char parent[M12_ASSET_DATA_DIR_CAPACITY];
    char titlePath[ASSET_PATH_MAX];
    char md5[M12_ASSET_MD5_CAPACITY];
    const char* separator;
    const char* nextSeparator;
    size_t prefixLength = 0U;
    int titleIndex;
    if (!graphicsPath || graphicsPath[0] == '\0') {
        return 0;
    }
    if (m12_path_is_virtual_asset(graphicsPath)) {
        separator = strstr(graphicsPath, "::");
        while (separator &&
               (nextSeparator = strstr(separator + 2, "::")) != NULL) {
            separator = nextSeparator;
        }
        if (!separator || separator == graphicsPath) {
            return 0;
        }
        prefixLength = (size_t)(separator - graphicsPath) + 2U;
    } else if (!FSP_ParentDir(parent, sizeof(parent), graphicsPath)) {
        return 0;
    }
    for (titleIndex = 0; titleNames[titleIndex] != NULL; ++titleIndex) {
        if (prefixLength > 0U) {
            if (snprintf(titlePath, sizeof(titlePath), "%.*s%s",
                         (int)prefixLength, graphicsPath,
                         titleNames[titleIndex]) >= (int)sizeof(titlePath)) {
                continue;
            }
        } else if (FSP_FindUniqueFileIgnoreCase(parent, titleNames[titleIndex],
                                                titlePath, sizeof(titlePath)) != 1) {
            continue;
        }
        if (!m12_path_md5_hex(titlePath, md5)) {
            continue;
        }
        if (strcmp(md5, titleMd5) == 0) {
            return 1;
        }
    }
    return 0;
}

/* ReDMCSB COMPILE.H:199-243 gives A31E its APPB.FTL/BJELoad_R route; lines
 * 246-269 bind the A31M/A33M language selector and versioned KAOS.FTL.
 * APPA.C:51-81 reaches APPB through APPA.FTL and ANIM.FTL; APPA also starts
 * the optional original SWSH.FTL presentation. Keep this identity check
 * separate from the required DUNGEON.DAT role: ReDMCSB LOADSAVE.C:F0435
 * opens the dungeon after selecting a valid edition. M12's required-file
 * inventory must still report an absent dungeon and block launch, while
 * retaining the matched graphics receipt for a useful diagnosis. */
static int m12_csb_amiga31_startup_package_identity_ready(
    const char* graphicsPath, const char* versionId) {
    static const char* const multiStartupLabels[] = {
        "APPA.FTL", "ANIM.FTL", "APPB.FTL", "KAOS.FTL", NULL
    };
    static const char* const englishStartupLabels[] = {
        "APPB.FTL", "BJELoad_R", NULL
    };
    const char* const* startupLabels;
    char parent[M12_ASSET_DATA_DIR_CAPACITY];
    const char* separator;
    const char* nextSeparator;
    size_t prefixLength = 0U;
    size_t index;

    if (!graphicsPath || graphicsPath[0] == '\0' || !versionId) return 0;
    if (strcmp(versionId, "amiga31-multi") == 0) {
        startupLabels = multiStartupLabels;
    } else if (strcmp(versionId, "amiga31-en") == 0) {
        startupLabels = englishStartupLabels;
    } else {
        return 0;
    }
    if (m12_path_is_virtual_asset(graphicsPath)) {
        separator = strstr(graphicsPath, "::");
        while (separator &&
               (nextSeparator = strstr(separator + 2, "::")) != NULL) {
            separator = nextSeparator;
        }
        if (!separator || separator == graphicsPath || separator[2] == '\0') {
            return 0;
        }
        prefixLength = (size_t)(separator - graphicsPath) + 2U;
    } else if (!FSP_ParentDir(parent, sizeof(parent), graphicsPath)) {
        return 0;
    }

    for (index = 0U; startupLabels[index] != NULL; ++index) {
        char startupPath[ASSET_PATH_MAX];
        char md5[M12_ASSET_MD5_CAPACITY];
        if (prefixLength > 0U) {
            if (snprintf(startupPath, sizeof(startupPath), "%.*s%s",
                         (int)prefixLength, graphicsPath,
                         startupLabels[index]) >= (int)sizeof(startupPath)) {
                return 0;
            }
        } else if (FSP_FindUniqueFileIgnoreCase(parent, startupLabels[index],
                                                startupPath, sizeof(startupPath)) != 1) return 0;
        if (!m12_path_md5_hex(startupPath, md5) ||
            !m12_csb_amiga_sidecar_md5_matches(versionId,
                                                startupLabels[index], md5)) {
            return 0;
        }
    }
    return 1;
}

static void m12_require_csb_amiga31_package_identity(
    M12_AssetStatus* status, int gameIndex) {
    int amigaIndex;
    M12_AssetVersionStatus* amiga;

    if (!status || gameIndex < 0 ||
        strcmp(g_games[gameIndex].gameId, "csb") != 0) {
        return;
    }
    /* English C03/C02 programs must be present even when the generic
     * graphics hash scan already matched the edition. A later rescue pass
     * cannot revoke an incomplete earlier match. */
    {
        static const char *const englishIds[] = { "amiga31-en", "amiga35-en" };
        size_t i;
        for (i = 0u; i < 2u; ++i) {
            int index = M12_AssetStatus_FindVersionIndex("csb", englishIds[i]);
            if (index < 0) continue;
            M12_AssetVersionStatus *english = &status->versions[gameIndex][index];
            if (english->matched && !csb_v1_amiga_english_package_ready(
                    english->matchedPath, englishIds[i])) {
                english->matched = 0;
                english->matchedPath[0] = '\0';
                english->matchedMd5[0] = '\0';
            }
        }
    }
    amigaIndex = M12_AssetStatus_FindVersionIndex("csb", "amiga31-multi");
    if (amigaIndex < 0) {
        return;
    }
    amiga = &status->versions[gameIndex][amigaIndex];
    if (!amiga->matched) {
        return;
    }
    if (m12_csb_graphics_has_amiga31_title(amiga->matchedPath) &&
        m12_csb_amiga31_startup_package_identity_ready(
            amiga->matchedPath, "amiga31-multi")) {
        return;
    }
    /* These graphics bytes also appear in development/reference corpora.
     * CSB had no DOS/Windows release, so only a same-package TITL.DAT plus
     * the authenticated APPA/ANIM/APPB/KAOS handoff is a playable A31M/A33M
     * catalogue row. SWSH.FTL is an optional prelude: ReDMCSB ignores a
     * missing FTL_SWSH result and continues into the required title chain. */
    amiga->matched = 0;
    amiga->matchedPath[0] = '\0';
    amiga->matchedMd5[0] = '\0';
}

static size_t m12_required_file_count_for_game(const char* gameId) {
    size_t i;
    size_t count = 0U;
    if (!gameId) {
        return 0U;
    }
    for (i = 0U; g_requiredFiles[i].gameId != NULL; ++i) {
        if (strcmp(g_requiredFiles[i].gameId, gameId) == 0) {
            ++count;
        }
    }
    return count;
}

static const M12_AssetVersionStatus* m12_first_matched_version(const M12_AssetStatus* status,
                                                               int gameIndex) {
    const M12_GameVersionSpec* gameSpec;
    size_t i;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT) {
        return NULL;
    }
    gameSpec = &g_games[gameIndex];
    for (i = 0U; i < gameSpec->versionCount; ++i) {
        const M12_AssetVersionStatus* version = &status->versions[gameIndex][i];
        if (version->matched) {
            return version;
        }
    }
    return NULL;
}

static int m12_version_can_satisfy_required_file(const M12_AssetVersionStatus* version,
                                                 const M12_RequiredFileSpec* required) {
    if (!version || !required) {
        return 0;
    }
    if (strcmp(required->gameId, "dm2") == 0 &&
        strcmp(required->roleId, "graphics") == 0 &&
        version->versionId &&
        strcmp(version->versionId, "pc98-ja-demo") == 0) {
        return 0;
    }
    return 1;
}

static const M12_AssetVersionStatus* m12_first_matched_required_version(
    const M12_AssetStatus* status,
    int gameIndex,
    const M12_RequiredFileSpec* required) {
    const M12_GameVersionSpec* gameSpec;
    size_t i;
    if (!status || !required || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT) {
        return NULL;
    }
    gameSpec = &g_games[gameIndex];
    for (i = 0U; i < gameSpec->versionCount; ++i) {
        const M12_AssetVersionStatus* version = &status->versions[gameIndex][i];
        if (version->matched &&
            m12_version_can_satisfy_required_file(version, required)) {
            return version;
        }
    }
    return NULL;
}

/* DM2 retail ports do not share one dungeon payload hash.  The graphics
 * identity selects the byte order and therefore the only valid companion:
 * PC is little-endian, FM Towns has its own G1 payload, and Amiga shares the
 * authenticated 68k big-endian dungeon with the Macintosh release. */
static const char* m12_dm2_dungeon_md5_for_matched_version(
    const M12_AssetStatus* status,
    int gameIndex,
    const M12_RequiredFileSpec* required) {
    const M12_AssetVersionStatus* version;
    if (!status || !required || strcmp(required->gameId, "dm2") != 0 ||
        strcmp(required->roleId, "dungeon") != 0) {
        return m12_effective_required_md5(required);
    }
    version = m12_first_matched_required_version(status, gameIndex, required);
    if (!version || !version->versionId) {
        return m12_effective_required_md5(required);
    }
    if (strcmp(version->versionId, "fmtowns-ja") == 0) {
        return "74c7549f174574201988bf936385841a";
    }
    if (strcmp(version->versionId, "amiga-en") == 0 ||
        strcmp(version->versionId, "mac-en-retail") == 0) {
        return "719ae78bc124027806c65491a256827d";
    }
    return m12_effective_required_md5(required);
}

static int m12_required_hash_matches_any_root(const char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
                                              size_t rootCount,
                                              const char* md5,
                                              char matchedPath[M12_ASSET_DATA_DIR_CAPACITY],
                                              char matchedHash[M12_ASSET_MD5_CAPACITY],
                                              int looseFilesOnly) {
    size_t rootIndex;
    char path[ASSET_PATH_MAX];
    if (!md5 || md5[0] == '\0') {
        return 0;
    }
    for (rootIndex = 0U; rootIndex < rootCount; ++rootIndex) {
#ifdef FIRESTAFF_ASSET_STATUS_TESTING
        g_m12ScanMetrics.requiredHashLookups++;
#endif
        if (looseFilesOnly) {
            const char* md5List[2];
            char paths[1][ASSET_PATH_MAX];
            int matched[1];
            md5List[0] = md5;
            md5List[1] = NULL;
            memset(paths, 0, sizeof(paths));
            memset(matched, 0, sizeof(matched));
            if (asset_find_all_files_by_md5_list(roots[rootIndex],
                                                 md5List,
                                                 paths,
                                                 matched,
                                                 1,
                                                 32) > 0 &&
                matched[0]) {
                m12_copy_string(matchedPath,
                                M12_ASSET_DATA_DIR_CAPACITY,
                                paths[0]);
                m12_copy_string(matchedHash, M12_ASSET_MD5_CAPACITY, md5);
                return 1;
            }
        } else if (asset_find_by_md5(roots[rootIndex], md5, path, (int)sizeof(path), 32)) {
            m12_copy_string(matchedPath, M12_ASSET_DATA_DIR_CAPACITY, path);
            m12_copy_string(matchedHash, M12_ASSET_MD5_CAPACITY, md5);
            return 1;
        }
    }
    return 0;
}

static int m12_required_hash_matches_fast_candidates(
    const char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
    size_t rootCount,
    const M12_RequiredFileSpec* spec,
    const char* md5,
    char matchedPath[M12_ASSET_DATA_DIR_CAPACITY],
    char matchedHash[M12_ASSET_MD5_CAPACITY]) {
    const char* const* subdirs;
    size_t rootIndex;
    if (!roots || !spec || !spec->label || !md5 || md5[0] == '\0') {
        return 0;
    }
    subdirs = m12_fast_candidate_subdirs_for_game(spec->gameId);
    if (!subdirs) {
        return 0;
    }
    for (rootIndex = 0U; rootIndex < rootCount; ++rootIndex) {
        size_t subdirIndex;
        for (subdirIndex = 0U; subdirs[subdirIndex] != NULL; ++subdirIndex) {
            char dir[M12_ASSET_DATA_DIR_CAPACITY];
            char path[M12_ASSET_DATA_DIR_CAPACITY];
            if (!m12_join_optional_subdir(dir, sizeof(dir),
                                          roots[rootIndex],
                                          subdirs[subdirIndex]) ||
                !FSP_JoinPath(path, sizeof(path), dir, spec->label)) {
                continue;
            }
            if (m12_file_md5_matches_spec(path, md5)) {
                m12_copy_string(matchedPath, M12_ASSET_DATA_DIR_CAPACITY, path);
                m12_copy_string(matchedHash, M12_ASSET_MD5_CAPACITY, md5);
                return 1;
            }
        }
    }
    return 0;
}

/* A required role can have platform-specific original payloads.  Keep the
 * catalog compact by accepting a semicolon-separated set of verified MD5
 * values, while still returning the exact member that was found. */
static int m12_required_hash_matches_alternatives(
    const char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
    size_t rootCount,
    const M12_RequiredFileSpec* spec,
    const char* alternatives,
    char matchedPath[M12_ASSET_DATA_DIR_CAPACITY],
    char matchedHash[M12_ASSET_MD5_CAPACITY],
    int looseFilesOnly) {
    const char* cursor = alternatives;
    if (!alternatives || alternatives[0] == '\0') {
        return 0;
    }
    while (*cursor != '\0') {
        const char* end = strchr(cursor, ';');
        size_t length = end ? (size_t)(end - cursor) : strlen(cursor);
        char md5[M12_ASSET_MD5_CAPACITY];
        if (length > 0U && length < sizeof(md5)) {
            memcpy(md5, cursor, length);
            md5[length] = '\0';
            if (m12_required_hash_matches_fast_candidates(roots, rootCount,
                                                          spec, md5,
                                                          matchedPath, matchedHash) ||
                m12_required_hash_matches_any_root(roots, rootCount, md5,
                                                   matchedPath, matchedHash,
                                                   looseFilesOnly)) {
                return 1;
            }
        }
        if (!end) {
            break;
        }
        cursor = end + 1;
    }
    return 0;
}

/* A direct loose graphics selection owns the DM2 receipt. Its parent is
 * searched for companions, never used to replace it with another edition. */
static void m12_select_dm2_loose_file(M12_AssetStatus* status, int gameIndex,
                                      const char* selected) {
    char md5[33];
    size_t i;
    if (strcmp(g_games[gameIndex].gameId, "dm2") != 0 || !selected ||
        !FSP_FileExists(selected) || m12_explicit_path_is_archive(selected)) return;
    if (!asset_file_md5_hex(selected, md5)) md5[0] = '\0';
    for (i = 0u; i < g_games[gameIndex].versionCount; ++i) {
        M12_AssetVersionStatus* version = &status->versions[gameIndex][i];
        const char* expected = m12_effective_version_md5(&g_games[gameIndex].versions[i]);
        version->matched = expected && strcmp(md5, expected) == 0;
        version->matchedPath[0] = '\0';
        version->matchedMd5[0] = '\0';
        if (version->matched) {
            m12_copy_string(version->matchedPath, sizeof(version->matchedPath), selected);
            m12_copy_string(version->matchedMd5, sizeof(version->matchedMd5), md5);
        }
    }
}

/* A selected container owns the DM1 result even beside other ready copies. */
static void m12_select_dm1_archive_owner(M12_AssetStatus* status, int gameIndex,
                                         const char* selected) {
    size_t i, size;
    if (strcmp(g_games[gameIndex].gameId, "dm1") != 0 ||
        !m12_dm1_requested_archive_owner(selected)) return;
    size = strlen(selected);
    for (i = 0U; i < g_games[gameIndex].versionCount; ++i) {
        M12_AssetVersionStatus* version = &status->versions[gameIndex][i];
        if (version->matched && strncmp(version->matchedPath, selected, size) == 0 &&
            strncmp(version->matchedPath + size, "::", 2U) == 0) continue;
        version->matched = 0;
        version->matchedPath[0] = version->matchedMd5[0] = '\0';
    }
}

static void m12_select_dm1_loose_file(M12_AssetStatus* status, int gameIndex,
                                      const char* selected) {
    char md5[33], dungeon[ASSET_PATH_MAX];
    size_t i;
    int townsLanguage, ownerReady;
    if (strcmp(g_games[gameIndex].gameId, "dm1") != 0 || !selected ||
        !FSP_FileExists(selected) || !asset_file_md5_hex(selected, md5)) return;
    townsLanguage = m12_dm1_towns_graphics_language(md5);
    if (!m12_dm1_loose_dungeon_md5(md5) && townsLanguage < 0) return;
    if (townsLanguage >= 0) {
        /* Retain authenticated graphics evidence for the required-file
         * report. Native admission below rejects this exact owner before
         * materialization when its programs or language dungeon are absent. */
        ownerReady = 1;
    } else {
        ownerReady = m12_dm1_complete_default_owner(selected, md5, dungeon, status->dm1DungeonLanguage);
    }
    for (i = 0U; i < g_games[gameIndex].versionCount; ++i) {
        M12_AssetVersionStatus* version = &status->versions[gameIndex][i];
        version->matched = ownerReady && strcmp(md5, m12_effective_version_md5(
            &g_games[gameIndex].versions[i])) == 0;
        version->matchedPath[0] = version->matchedMd5[0] = '\0';
        if (version->matched) {
            m12_copy_string(version->matchedPath, sizeof(version->matchedPath), selected);
            m12_copy_string(version->matchedMd5, sizeof(version->matchedMd5), md5);
        }
    }
}

/* Archive diagnostics stay inside the explicit physical owner. Batch lookup
 * chooses one original graphics candidate per hash; it does not admit a game. */
static int m12_dm1_selected_report_graphics(const char* selected,
    char graphics[ASSET_PATH_MAX], char md5[33]) {
    enum { count = sizeof(g_dm1Versions) / sizeof(g_dm1Versions[0]) };
    const char* hashes[count + 1];
    int matched[count];
    char (*paths)[ASSET_PATH_MAX];
    size_t i, used = 0U, length = strlen(selected);
    int found = 0;
    if (length >= ASSET_PATH_MAX) return 0;
    if (!m12_dm1_requested_archive_owner(selected)) {
        if (!asset_file_md5_hex(selected, md5) ||
            (!m12_dm1_loose_dungeon_md5(md5) && m12_dm1_towns_graphics_language(md5) < 0)) return 0;
        m12_copy_string(graphics, ASSET_PATH_MAX, selected);
        return 1;
    }
    for (i = 0U; i < count; ++i)
        if (m12_dm1_loose_dungeon_md5(g_dm1Versions[i].md5))
            hashes[used++] = g_dm1Versions[i].md5;
    hashes[used] = NULL;
    paths = calloc(count, sizeof(*paths));
    if (!paths) return 0;
    memset(matched, 0, sizeof(matched));
    (void)asset_find_all_by_md5_list(selected, hashes, paths, matched, (int)used, 0);
    for (i = 0U; i < used; ++i) {
        if (!matched[i] || (strcmp(paths[i], selected) != 0 &&
            !(strncmp(paths[i], selected, length) == 0 &&
              strncmp(paths[i] + length, "::", 2U) == 0))) continue;
        if (!asset_file_md5_hex(paths[i], md5) || strcmp(md5, hashes[i]) != 0) continue;
        m12_copy_string(graphics, ASSET_PATH_MAX, paths[i]);
        found = 1;
        break;
    }
    free(paths);
    return found;
}

/* GS admission is deliberately separate from the shared graphics hash pass.
 * All four files must be authenticated in the same original ProDOS owner. */
static void m12_admit_dm1_iigs(M12_AssetStatus* status, size_t gameIndex,
    char roots[][M12_ASSET_DATA_DIR_CAPACITY], size_t rootCount,
    const char* requested, const M12_AssetStatusScanOptions* options) {
#ifndef FIRESTAFF_ASSET_STATUS_TESTING
    DM1_V1_IigsInstallation* owners;
    int found[2] = {0, 0}, edition, failed = 0;
    size_t root;
    if (strcmp(g_games[gameIndex].gameId, "dm1") != 0) return;
    owners = calloc(2U, sizeof(*owners));
    if (!owners) return;
    for (edition = 0; edition < 2 && !failed; ++edition) {
        size_t count = requested && requested[0] ? 1U : rootCount;
        for (root = 0; root < count; ++root) {
            const char* path = requested && requested[0] ? requested : roots[root];
            int result;
            if (status->scanProgress.cancelRequested ||
                (options && options->cancelFlag && *options->cancelFlag)) {
                failed = 1;
                break;
            }
            result = dm1_v1_iigs_installation_find(path, 20 + edition, &owners[edition]);
            if (result < 0) {
                fprintf(stderr, "firestaff: media-discovery-incomplete game=dm1 platform=apple-iigs path=%s reason=%s\n",
                    path, result == -2 ? "candidate-limit" : "invalid-or-allocation");
                failed = 1;
                break;
            }
            if (result == 1) { found[edition] = 1; break; }
        }
    }
    if (status->scanProgress.cancelRequested ||
        (options && options->cancelFlag && *options->cancelFlag)) failed = 1;
    if (!failed) for (edition = 0; edition < 2; ++edition) {
        int index;
        M12_AssetVersionStatus* version;
        if (!found[edition]) continue;
        index = M12_AssetStatus_FindVersionIndex("dm1", edition ? "iigs21-en" : "iigs20-en");
        if (index < 0) continue;
        version = &status->versions[gameIndex][index];
        version->matched = 1;
        m12_copy_string(version->matchedPath, sizeof(version->matchedPath), owners[edition].graphics_path);
        m12_copy_string(version->matchedMd5, sizeof(version->matchedMd5), "1045a36952e64eb2bc7b4c7b2965b112");
        status->originalFileCandidateFound = 1;
    }
    if (!failed && (found[0] || found[1])) {
        int selectedIndex = M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
            status, "dm1", M12_ARCH_AUTO);
        const M12_AssetVersionStatus* selected = selectedIndex >= 0 ?
            &status->versions[gameIndex][selectedIndex] : NULL;
        status->dm1Available = 1;
        if (selected && (strcmp(selected->versionId, "iigs20-en") == 0 ||
                         strcmp(selected->versionId, "iigs21-en") == 0)) {
            const DM1_V1_IigsInstallation* owner = &owners[strcmp(selected->versionId, "iigs21-en") == 0];
            const char* paths[4] = {owner->graphics_path, owner->dungeon_path, owner->program_path, owner->start_path};
            const char* roles[4] = {"graphics", "dungeon", "program", "startup"};
            const char* labels[4] = {"GRAPHICS.GAME", "DUNGEON.GAME", "DUNGEON.MASTER", "SYSTEM/START"};
            const char* hashes[4] = {"1045a36952e64eb2bc7b4c7b2965b112", "e10959de5ce74e48a17e2cc84d1c0b92",
                strcmp(selected->versionId, "iigs21-en") == 0 ? "eccc49e7b29ee233cfb10615e8ec86f3" : "51b9d22c7418651ee49ad77f37c80a3c",
                "3bcae225346ac24fb1975aa6d93f0fa6"};
            size_t role;
            memset(status->requiredFiles[gameIndex], 0, sizeof(status->requiredFiles[gameIndex]));
            status->requiredFileCounts[gameIndex] = 4U;
            for (role = 0; role < 4U; ++role) {
                M12_AssetRequiredFileStatus* file = &status->requiredFiles[gameIndex][role];
                file->gameId = "dm1"; file->roleId = roles[role]; file->label = labels[role];
                file->required = file->matched = 1;
                m12_copy_string(file->matchedPath, sizeof(file->matchedPath), paths[role]);
                m12_copy_string(file->sourcePath, sizeof(file->sourcePath), paths[role]);
                m12_copy_string(file->matchedHash, sizeof(file->matchedHash), hashes[role]);
            }
            m12_copy_string(status->runtimeDataDirs[gameIndex], sizeof(status->runtimeDataDirs[gameIndex]), owner->graphics_path);
        }
    }
    free(owners);
#else
    (void)status; (void)gameIndex; (void)roots; (void)rootCount; (void)requested; (void)options;
#endif
}

/* Rejected startup completeness must not erase separately authenticated
 * selected files from the missing-file report. Verify the selected default
 * world independently and identify missing startup companions. This is evidence
 * only: no version row or launch-availability flag is changed. */
static void m12_report_dm1_selected_files(M12_AssetStatus* status,
    int gameIndex, const char* selected) {
    char md5[33], graphics[ASSET_PATH_MAX];
    size_t i;
    if (strcmp(g_games[gameIndex].gameId, "dm1") != 0 || status->dm1Available ||
        !selected || strstr(selected, "::") || FSP_DirExists(selected) ||
        !FSP_FileExists(selected) ||
        !m12_dm1_selected_report_graphics(selected, graphics, md5)) return;
    for (i = 0U; i < status->requiredFileCounts[gameIndex]; ++i) {
        M12_AssetRequiredFileStatus* file = &status->requiredFiles[gameIndex][i];
        if (!file->roleId || strcmp(file->roleId, "graphics") != 0) continue;
        file->matched = 1;
        m12_copy_string(file->matchedPath, sizeof(file->matchedPath), graphics);
        m12_copy_string(file->sourcePath, sizeof(file->sourcePath), graphics);
        m12_copy_string(file->matchedHash, sizeof(file->matchedHash), md5);
        status->originalFileCandidateFound = 1;
        break;
    }
    if (m12_dm1_loose_dungeon_md5(md5)) {
        char dungeon[ASSET_PATH_MAX], dungeonMd5[33];
        int valid = m12_dm1_default_dungeon_identity(graphics, md5, dungeon, dungeonMd5, status->dm1DungeonLanguage);
        for (i = 0U; i < status->requiredFileCounts[gameIndex]; ++i) {
            M12_AssetRequiredFileStatus* file = &status->requiredFiles[gameIndex][i];
            if (!file->roleId || strcmp(file->roleId, "dungeon") != 0) continue;
            if (status->dm1DungeonLanguage != 0 &&
                (strcmp(md5, "f934d97e43e1ba6e5159839acbcd0611") == 0 ||
                 strcmp(md5, "7f9458e4a3972d06e649a6fa85a7f34b") == 0))
                file->label = m12_dm1_world_name(md5, status->dm1DungeonLanguage);
            file->matched = valid;
            file->matchedPath[0] = file->sourcePath[0] = file->matchedHash[0] = '\0';
            if (valid) {
                m12_copy_string(file->matchedPath, sizeof(file->matchedPath), dungeon);
                m12_copy_string(file->sourcePath, sizeof(file->sourcePath), dungeon);
                m12_copy_string(file->matchedHash, sizeof(file->matchedHash), dungeonMd5);
            }
            break;
        }
        if (valid) {
            const char* missing = m12_dm1_missing_startup_companion(graphics, md5, dungeonMd5, status->dm1DungeonLanguage);
            if (missing && status->requiredFileCounts[gameIndex] < M12_ASSET_MAX_REQUIRED_FILES_PER_GAME) {
                M12_AssetRequiredFileStatus* file = &status->requiredFiles[gameIndex]
                    [status->requiredFileCounts[gameIndex]++];
                memset(file, 0, sizeof(*file));
                file->gameId = "dm1";
                file->roleId = "startup-companion";
                file->label = missing;
                file->required = 1;
                m12_copy_string(file->sourcePath, sizeof(file->sourcePath), graphics);
            }
        }
    }
}

/* A selected original English Amiga graphics file is terminal. Later
 * preservation-package publishers may inventory neighboring editions, but
 * none may replace this C03/C02/dungeon owner (COMPILE.H:207-213,274-282). */
static void m12_select_csb_english_loose_file(M12_AssetStatus *status,
    int gameIndex, const char *selected) {
    char md5[33];
    const char *id;
    size_t i;
    if (strcmp(g_games[gameIndex].gameId, "csb") != 0 || !selected ||
        !FSP_FileExists(selected) || !asset_file_md5_hex(selected, md5)) return;
    id = strcmp(md5, "21197b1d4994fd835c403d5a33dcac2b") == 0 ? "amiga31-en" :
         strcmp(md5, "291e1bc6803e3dc4b974c60117ca5d68") == 0 ? "amiga35-en" : NULL;
    if (!id) return;
    for (i = 0u; i < g_games[gameIndex].versionCount; ++i) {
        M12_AssetVersionStatus *version = &status->versions[gameIndex][i];
        version->matched = strcmp(version->versionId, id) == 0 &&
            csb_v1_amiga_english_package_ready(selected, id) &&
            (strcmp(id, "amiga31-en") != 0 ||
             m12_csb_amiga31_startup_package_identity_ready(selected, id));
        version->matchedPath[0] = version->matchedMd5[0] = '\0';
        if (version->matched) {
            m12_copy_string(version->matchedPath, sizeof(version->matchedPath), selected);
            m12_copy_string(version->matchedMd5, sizeof(version->matchedMd5), md5);
        }
    }
}

static int m12_fill_required_files(M12_AssetStatus* status,
                                   int gameIndex,
                                   const char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY],
                                   size_t rootCount,
                                   int looseFilesOnly) {
    const char* gameId;
    size_t i;
    size_t count = 0U;
    int allRequiredMatched = 1;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT) {
        return 0;
    }
    gameId = g_games[gameIndex].gameId;
    for (i = 0U; g_requiredFiles[i].gameId != NULL; ++i) {
        const M12_RequiredFileSpec* spec = &g_requiredFiles[i];
        M12_AssetRequiredFileStatus* fileStatus;
        const char* requiredMd5;
        if (strcmp(spec->gameId, gameId) != 0) {
            continue;
        }
        if (count >= M12_ASSET_MAX_REQUIRED_FILES_PER_GAME) {
            break;
        }
        fileStatus = &status->requiredFiles[gameIndex][count++];
        memset(fileStatus, 0, sizeof(*fileStatus));
        fileStatus->gameId = spec->gameId;
        fileStatus->roleId = spec->roleId;
        fileStatus->label = spec->label;
        requiredMd5 = m12_dm2_dungeon_md5_for_matched_version(status,
                                                               gameIndex,
                                                               spec);
        /* Every required-files entry is part of the gate.
         * The matchAnyVersion flag changes HOW we compute matched
         * (surface the version's matchedPath for filename-only
         * graphics, or run a hash fallback for hash-pinned files)
         * but never WHETHER the file is required. Forcing
         * required=1 keeps the launch_blocker popup honest: when
         * the user has no CSB data, the CSBGRAPH.DAT-equivalent
         * GRAPHICS.DAT row and the hash-pinned DUNGEON.DAT row
         * must both show up as missing. The earlier
         * `spec->matchAnyVersion ? 0 : 1` shortcut (introduced as
         * a side-effect of pass1039-1041 in commit 35d60e1b)
         * silently disabled the gate for filename-only graphics
         * rows on DM1/CSB/DM2 and made Nexus + Theron report
         * available-with-no-data because their sole required-file
         * row carried matchAnyVersion=1. */
        fileStatus->required = 1;
        if (spec->matchAnyVersion) {
            /* matchAnyVersion=true: filename-only graphics row.
             * Surface the first matched version's path so the
             * missing-files popup and report show where the runtime
             * will load the asset from. The version match itself
             * (m12_fill_game_versions) is what gates availability
             * upstream — this just propagates the result down. */
            const M12_AssetVersionStatus* version =
                m12_first_matched_required_version(status, gameIndex, spec);
            if (version) {
                fileStatus->matched = 1;
                m12_copy_string(fileStatus->matchedPath, sizeof(fileStatus->matchedPath), version->matchedPath);
                m12_copy_string(fileStatus->matchedHash, sizeof(fileStatus->matchedHash), version->matchedMd5);
            }
        } else if (strcmp(gameId, "dm1") == 0 &&
                   strcmp(spec->roleId, "dungeon") == 0 &&
                   m12_first_matched_required_version(status, gameIndex, spec) &&
                   !m12_path_is_virtual_asset(m12_first_matched_required_version(
                       status, gameIndex, spec)->matchedPath) &&
                   m12_dm1_loose_dungeon_md5(m12_first_matched_required_version(
                       status, gameIndex, spec)->matchedMd5)) {
            const M12_AssetVersionStatus* owner =
                m12_first_matched_required_version(status, gameIndex, spec);
            char dungeon[ASSET_PATH_MAX];
            if (status->dm1DungeonLanguage != 0 &&
                (strcmp(owner->matchedMd5, "f934d97e43e1ba6e5159839acbcd0611") == 0 ||
                 strcmp(owner->matchedMd5, "7f9458e4a3972d06e649a6fa85a7f34b") == 0))
                fileStatus->label = m12_dm1_world_name(owner->matchedMd5, status->dm1DungeonLanguage);
            if (m12_dm1_complete_default_owner(owner->matchedPath,
                                             owner->matchedMd5, dungeon, status->dm1DungeonLanguage)) {
                fileStatus->matched = 1;
                m12_copy_string(fileStatus->matchedPath, sizeof(fileStatus->matchedPath), dungeon);
                (void)asset_file_md5_hex(dungeon, fileStatus->matchedHash);
            }
        } else if (strcmp(gameId, "csb") == 0 &&
                   strcmp(spec->roleId, "dungeon") == 0 &&
                   m12_first_matched_required_version(status, gameIndex, spec) &&
                   (strcmp(m12_first_matched_required_version(status, gameIndex, spec)->versionId,
                           "amiga31-en") == 0 ||
                    strcmp(m12_first_matched_required_version(status, gameIndex, spec)->versionId,
                           "amiga31-multi") == 0 ||
                    strcmp(m12_first_matched_required_version(status, gameIndex, spec)->versionId,
                           "amiga35-en") == 0)) {
            const M12_AssetVersionStatus *owner =
                m12_first_matched_required_version(status, gameIndex, spec);
            /* A31M/A33M share the PC graphics digest. Their dungeon remains
             * an edition-local source file; a generic CSB hash search can
             * otherwise borrow CDATA data for an incomplete Amiga package.
             * ReDMCSB COMPILE.H:246-272 selects the Amiga program family and
             * LOADSAVE.C:F0435 opens DUNGEON.DAT from that selected package. */
            if (csb_v1_amiga_selected_companion(owner->matchedPath, "DUNGEON.DAT",
                    fileStatus->matchedPath, sizeof(fileStatus->matchedPath)) &&
                asset_file_matches_md5(fileStatus->matchedPath,
                    "6695d2acebce49f95db1d8f3a5c733de")) {
                fileStatus->matched = 1;
                m12_copy_string(fileStatus->matchedHash, sizeof(fileStatus->matchedHash),
                                "6695d2acebce49f95db1d8f3a5c733de");
            }
        } else if (strcmp(gameId, "dm2") == 0 &&
                   strcmp(spec->roleId, "dungeon") == 0) {
            const M12_AssetVersionStatus* owner =
                m12_first_matched_required_version(status, gameIndex, spec);
            char parent[M12_ASSET_DATA_DIR_CAPACITY];
            if (owner && !m12_path_is_virtual_asset(owner->matchedPath) &&
                FSP_ParentDir(parent, sizeof(parent), owner->matchedPath)) {
                const char* hashes[2] = {requiredMd5, NULL};
                char paths[1][ASSET_PATH_MAX];
                char dungeonParent[M12_ASSET_DATA_DIR_CAPACITY];
                int matched[1] = {0};
                if (asset_find_all_files_by_md5_list(parent, hashes, paths,
                                                      matched, 1, 0) > 0 &&
                    matched[0] &&
                    FSP_ParentDir(dungeonParent, sizeof(dungeonParent), paths[0]) &&
                    strcmp(parent, dungeonParent) == 0) {
                    fileStatus->matched = 1;
                    m12_copy_string(fileStatus->matchedPath,
                                    sizeof(fileStatus->matchedPath), paths[0]);
                    m12_copy_string(fileStatus->matchedHash,
                                    sizeof(fileStatus->matchedHash), requiredMd5);
                }
            } else if (m12_required_hash_matches_alternatives(
                           roots, rootCount, spec, requiredMd5,
                           fileStatus->matchedPath, fileStatus->matchedHash,
                           looseFilesOnly)) {
                fileStatus->matched = 1;
            }
        } else if (m12_required_hash_matches_alternatives(
                       roots, rootCount, spec, requiredMd5,
                       fileStatus->matchedPath, fileStatus->matchedHash,
                       looseFilesOnly)) {
            fileStatus->matched = 1;
        }
        if (fileStatus->required && !fileStatus->matched) {
            allRequiredMatched = 0;
        }
    }
    status->requiredFileCounts[gameIndex] = count;
    return count > 0U && allRequiredMatched;
}

static void m12_prefer_dm2_loose_graphics_runtime_dir(M12_AssetStatus* status,
                                                       int gameIndex) {
    const M12_GameVersionSpec* gameSpec;
    const M12_AssetRequiredFileStatus* graphics = NULL;
    size_t i;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT) {
        return;
    }
    gameSpec = &g_games[gameIndex];
    if (strcmp(gameSpec->gameId, "dm2") != 0) {
        return;
    }
    {
        static const char* const pcGraphicsMd5 =
            "25247ede4dabb6a71e5dabdfbcd5907d";
        static const char* const pcDungeonMd5 =
            "6caccd7875009e82fe2e28e7f6d6adc0";
        const char* rootsToProbe[4] = { status->dataDir, NULL, NULL, NULL };
        char candidates[3][M12_ASSET_DATA_DIR_CAPACITY];
        char graphicsPath[M12_ASSET_DATA_DIR_CAPACITY];
        char dungeonPath[M12_ASSET_DATA_DIR_CAPACITY];
        char graphicsMd5[33];
        char dungeonMd5[33];
        size_t probeCount = 1U;
        size_t probeIndex;
        if (status->dataDir[0] != '\0' &&
            FSP_JoinPath(candidates[0], sizeof(candidates[0]),
                         status->dataDir, "dos_extract/data")) {
            rootsToProbe[probeCount++] = candidates[0];
        }
        if (status->dataDir[0] != '\0' &&
            FSP_JoinPath(candidates[1], sizeof(candidates[1]),
                         status->dataDir, "data")) {
            rootsToProbe[probeCount++] = candidates[1];
        }
        if (status->dataDir[0] != '\0' &&
            FSP_JoinPath(candidates[2], sizeof(candidates[2]),
                         status->dataDir, "dm2/dos_extract/data")) {
            rootsToProbe[probeCount++] = candidates[2];
        }
        for (probeIndex = 0U; probeIndex < probeCount; ++probeIndex) {
            if (!rootsToProbe[probeIndex] ||
                !FSP_JoinPath(graphicsPath, sizeof(graphicsPath),
                              rootsToProbe[probeIndex], "graphics.dat") ||
                !FSP_JoinPath(dungeonPath, sizeof(dungeonPath),
                              rootsToProbe[probeIndex], "dungeon.dat") ||
                !m12_file_md5_hex(graphicsPath, graphicsMd5) ||
                !m12_file_md5_hex(dungeonPath, dungeonMd5) ||
                strcmp(graphicsMd5, pcGraphicsMd5) != 0 ||
                strcmp(dungeonMd5, pcDungeonMd5) != 0) {
                continue;
            }
            m12_copy_string(status->runtimeDataDirs[gameIndex],
                            sizeof(status->runtimeDataDirs[gameIndex]),
                            rootsToProbe[probeIndex]);
            return;
        }
    }
    /* Required-file matching is the authoritative owner selection.  A DOS
     * install may have a verified GRAPHICS.DAT/DUNGEON.DAT pair while the
     * version inventory also reports a package archive first.  Do not let
     * that unrelated archive replace the loose directory handed to the boot
     * owner. */
    for (i = 0U; i < status->requiredFileCounts[gameIndex]; ++i) {
        const M12_AssetRequiredFileStatus* candidate =
            &status->requiredFiles[gameIndex][i];
        char assetDir[M12_ASSET_DATA_DIR_CAPACITY];
        if (!candidate->matched || !candidate->matchedPath[0] ||
            m12_path_is_virtual_asset(candidate->matchedPath) ||
            !candidate->roleId || strcmp(candidate->roleId, "graphics") != 0 ||
            !FSP_ParentDir(assetDir, sizeof(assetDir), candidate->matchedPath)) {
            continue;
        }
        m12_copy_string(status->runtimeDataDirs[gameIndex],
                        sizeof(status->runtimeDataDirs[gameIndex]), assetDir);
        return;
    }
    for (i = 0U; i < status->requiredFileCounts[gameIndex]; ++i) {
        const M12_AssetRequiredFileStatus* candidate =
            &status->requiredFiles[gameIndex][i];
        if (candidate->roleId && strcmp(candidate->roleId, "graphics") == 0 &&
            candidate->matched &&
            !m12_path_is_virtual_asset(candidate->matchedPath)) {
            graphics = candidate;
            break;
        }
    }
    if (!graphics || graphics->matchedHash[0] == '\0') {
        return;
    }
    for (i = 0U; i < gameSpec->versionCount; ++i) {
        M12_AssetVersionStatus* version = &status->versions[gameIndex][i];
        char assetDir[M12_ASSET_DATA_DIR_CAPACITY];
        if (!version->matched ||
            strcmp(version->matchedMd5, graphics->matchedHash) != 0) {
            continue;
        }
        /* The required-file gate has authenticated a loose GRAPHICS.DAT
         * under the selected root.  It is the executable install route, so
         * prefer it to a duplicate virtual archive member selected by the
         * version inventory.  The sibling DUNGEON.DAT was verified by the
         * same gate.  No cache materialization or file copy is involved. */
        m12_copy_string(version->matchedPath, sizeof(version->matchedPath),
                        graphics->matchedPath);
        if (FSP_ParentDir(assetDir, sizeof(assetDir), graphics->matchedPath)) {
            m12_copy_string(status->runtimeDataDirs[gameIndex],
                            sizeof(status->runtimeDataDirs[gameIndex]),
                            assetDir);
        }
        return;
    }
}

static void m12_preserve_dm1_game_data_root(M12_AssetStatus* status,
                                             int gameIndex) {
    char parent[M12_ASSET_DATA_DIR_CAPACITY];
    const char* runtimeDir;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT ||
        strcmp(g_games[gameIndex].gameId, "dm1") != 0 ||
        status->dataDir[0] == '\0') {
        return;
    }
    runtimeDir = status->runtimeDataDirs[gameIndex];
    /* A DM1 ZIP directly inside the configured data root has the same
     * physical parent as <data-root>/dm1, but the archive itself is the
     * runtime owner. Only collapse an actual directory leaf; treating the
     * ZIP file as a game subdirectory silently hands M11 the containing
     * folder and lets a sibling edition take over. */
    if (!runtimeDir[0] || !FSP_DirExists(runtimeDir) ||
        m12_path_is_virtual_asset(runtimeDir) ||
        !FSP_ParentDir(parent, sizeof(parent), runtimeDir) ||
        strcmp(parent, status->dataDir) != 0) {
        return;
    }
    /* The canonical data tree stores DM1 under <data-root>/dm1.  The
     * authenticated GRAPHICS.DAT owner is that leaf, but M11's DM1 loader
     * receives the selected data root and resolves the leaf itself.  Keep
     * that root stable for launcher and CLI handoff, including symlink roots. */
    m12_copy_string(status->runtimeDataDirs[gameIndex],
                    sizeof(status->runtimeDataDirs[gameIndex]),
                    status->dataDir);
}

static void m12_normalize_dm2_runtime_owner(M12_AssetStatus* status,
                                            int gameIndex) {
    char physicalAssetDir[M12_ASSET_DATA_DIR_CAPACITY];
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT ||
        strcmp(g_games[gameIndex].gameId, "dm2") != 0 ||
        m12_path_is_virtual_asset(status->runtimeDataDirs[gameIndex])) {
        return;
    }
    /* Cache admission compares the original logical matched paths first.
     * The launch handoff must then use the same physical DATA directory as
     * dm2_v1_boot_scan_assets(), which resolves the user's data symlink before
     * publishing its boot profile.  This keeps M12 and M11 on one
     * hash-selected owner without copying, unpacking or substituting data. */
    if (FSP_ResolvePhysicalPath(physicalAssetDir, sizeof(physicalAssetDir),
                                status->runtimeDataDirs[gameIndex])) {
        m12_copy_string(status->runtimeDataDirs[gameIndex],
                        sizeof(status->runtimeDataDirs[gameIndex]),
                        physicalAssetDir);
    }
}

static void m12_apply_required_game_availability(M12_AssetStatus* status,
                                                 int gameIndex,
                                                 int available) {
    const char* gameId;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT) {
        return;
    }
    gameId = g_games[gameIndex].gameId;
    if (strcmp(gameId, "dm1") == 0) {
        int rejected = 0;
        const char* missingLauncher = NULL;
        int missingDungeon = 0;
        char rejectedRoot[M12_ASSET_DATA_DIR_CAPACITY] = {0};
        for (size_t index = 0U; index < g_games[gameIndex].versionCount; ++index) {
            M12_AssetVersionStatus* version = &status->versions[gameIndex][index];
            if (version->matched && strstr(version->matchedPath, "::") &&
                m12_dm1_loose_dungeon_md5(version->matchedMd5)) {
                char dungeon[ASSET_PATH_MAX], md5[33];
                if (!m12_dm1_default_dungeon_owner(version->matchedPath,
                        version->matchedMd5, dungeon, md5, status->dm1DungeonLanguage)) {
                    fprintf(stderr, "firestaff: DM1 %s virtual dungeon owner rejected: %s\n",
                            version->versionId, version->matchedPath);
                    version->matched = 0;
                    version->matchedPath[0] = version->matchedMd5[0] = '\0';
                    rejected = missingDungeon = 1;
                    continue;
                }
            }
            if (version->matched && !strstr(version->matchedPath, "::") &&
                (strcmp(version->versionId, "fmtowns-en") == 0 ||
                 strcmp(version->versionId, "fmtowns-ja") == 0)) {
                char startupRoot[M12_ASSET_DATA_DIR_CAPACITY];
                const int japanese = strcmp(version->versionId, "fmtowns-ja") == 0;
                int nativeReady = m12_dm1_towns_loose_launcher_ready(
                    version->matchedPath, japanese, startupRoot);
                int dungeonReady = m12_dm1_towns_loose_dungeon_ready(version->matchedPath, japanese);
                if (!nativeReady || !dungeonReady) {
                    if (!dungeonReady) missingDungeon = 1;
                    if (!nativeReady) missingLauncher = japanese
                        ? "AUTOEXEC.BAT / TMENU.EXP / TMENU.ICN / TMENU.INF / JDM.EXP"
                        : "AUTOEXEC.BAT / TMENU.EXP / TMENU.ICN / TMENU.INF / EDM.EXP";
                    m12_copy_string(rejectedRoot, sizeof(rejectedRoot),
                                    startupRoot[0] ? startupRoot : version->matchedPath);
                    fprintf(stderr, "firestaff: DM1 %s loose native owner incomplete: %s\n",
                            version->versionId, version->matchedPath);
                    version->matched = 0;
                    version->matchedPath[0] = version->matchedMd5[0] = '\0';
                    rejected = 1;
                }
            }
            if (version->matched && strcmp(version->versionId, "amiga36-multi") == 0 &&
                !m12_dm1_amiga36_package_ready(version->matchedPath, status->dm1DungeonLanguage)) {
                version->matched = 0;
                version->matchedPath[0] = version->matchedMd5[0] = '\0';
                rejected = 1;
            }
        }
        if (rejected && !m12_first_matched_version(status, gameIndex)) {
            available = 0;
            if (missingDungeon) {
                for (size_t index = 0U; index < status->requiredFileCounts[gameIndex]; ++index) {
                    M12_AssetRequiredFileStatus* required = &status->requiredFiles[gameIndex][index];
                    if (required->roleId && strcmp(required->roleId, "dungeon") == 0) {
                        required->matched = 0;
                        required->matchedPath[0] = required->matchedHash[0] = '\0';
                        m12_copy_string(required->sourcePath, sizeof(required->sourcePath), rejectedRoot);
                    }
                }
            }
            /* These roles are game-wide. Never hide a playable sibling
             * edition because only the Towns native launcher is missing. */
            if (missingLauncher && status->requiredFileCounts[gameIndex] <
                                       M12_ASSET_MAX_REQUIRED_FILES_PER_GAME) {
                M12_AssetRequiredFileStatus* required = &status->requiredFiles[gameIndex]
                    [status->requiredFileCounts[gameIndex]++];
                memset(required, 0, sizeof(*required));
                required->gameId = "dm1";
                required->roleId = "native-launcher";
                required->label = missingLauncher;
                required->required = 1;
                m12_copy_string(required->sourcePath, sizeof(required->sourcePath), rejectedRoot);
            }
        }
        m12_publish_dm1_required_owner(status, gameIndex, 1);
        for (size_t index = 0U; index < status->requiredFileCounts[gameIndex]; ++index) {
            const M12_AssetRequiredFileStatus* required = &status->requiredFiles[gameIndex][index];
            if (required->required && !required->matched) available = 0;
        }
        status->dm1Available = available;
    } else if (strcmp(gameId, "csb") == 0) {
        status->csbAvailable = available;
    } else if (strcmp(gameId, "dm2") == 0) {
        status->dm2Available = available;
    } else if (strcmp(gameId, "nexus") == 0) {
        status->nexusAvailable = available;
    } else if (strcmp(gameId, "theron") == 0) {
        status->theronAvailable = available;
    }
}

/* A manually extracted F31 CD still contains both CDATA and CJDATA below a
 * common root.  Returning that root leaks the language selection back to M11:
 * the first executable discovered is F31E, even when the caller explicitly
 * selected F31J.  Flatten only the authenticated language-owned DAT pair into
 * a private cache, while copying the retail programs and presentation owners
 * that are shared by the CD.  This is an exact file copy from original media,
 * never a replacement asset or a generated package. */
static int m12_materialize_csb_fmtowns_loose_runtime_cache(
    const M12_AssetVersionStatus* version, const char* gameCacheDir) {
    static const char* const rootFiles[] = {
        "AUTOEXEC.BAT", "RUN386.EXE", "DICUTY.COM", "ENDING.ANM",
        "CHTWJ.EXP", "OAK2USR.DIC", "UTILE.EXP", "TBIOS.BIN",
        "SWITCHTW.EXP", "T_OAK2.EXE", "DRIVE_R.IMG", "UTILJ.EXP",
        "CONFIG.SYS", "IO.SYS", "CHTWE.EXP", "ANIMTW.EXP",
        "TITLE.ANM", "TMENU.EXP", "TBIOS.SYS", "CONTROL.EXE",
        "TMENU.ICN", "STORY.ANM", NULL
    };
    static const char* const portraitFiles[] = {
        "LEYLA.CMP", "TIGGY.CMP", "WUTSE.CMP", "LEIF.CMP", "ELIJA.CMP",
        "STAMM.CMP", "HALK.CMP", "ZED.CMP", "DAROOU.CMP", "CHANI.CMP",
        "SYRA.CMP", "IAIDO.CMP", "GANDO.CMP", "HISSSSA.CMP", "WUUF.CMP",
        "NABI.CMP", "AZIZI.CMP", "SONJA.CMP", "GOTHMOG.CMP", "BORIS.CMP",
        "MOPHUS.CMP", "ALEX.CMP", "HAWK.CMP", "LINFLAS.CMP", NULL
    };
    char dataDirectory[M12_ASSET_DATA_DIR_CAPACITY];
    char discRoot[M12_ASSET_DATA_DIR_CAPACITY];
    char sourcePath[M12_ASSET_DATA_DIR_CAPACITY];
    char destinationPath[M12_ASSET_DATA_DIR_CAPACITY];
    char destinationDataDirectory[M12_ASSET_DATA_DIR_CAPACITY];
    char portraitDirectory[M12_ASSET_DATA_DIR_CAPACITY];
    char destinationPortraitDirectory[M12_ASSET_DATA_DIR_CAPACITY];
    char md5[M12_ASSET_MD5_CAPACITY];
    const char* expectedDungeonMd5;
    const char* expectedMiniMd5;
    const char* dataDirectoryName;
    const char* otherDataDirectoryName;
    size_t i;

    if (!version || !version->versionId || !gameCacheDir ||
        (strcmp(version->versionId, "fmtowns-en") != 0 &&
         strcmp(version->versionId, "fmtowns-ja") != 0) ||
        m12_path_is_virtual_asset(version->matchedPath) ||
        !FSP_ParentDir(dataDirectory, sizeof(dataDirectory),
                       version->matchedPath) ||
        !FSP_ParentDir(discRoot, sizeof(discRoot), dataDirectory)) {
        return 0;
    }
    expectedDungeonMd5 = strcmp(version->versionId, "fmtowns-en") == 0
        ? "83c56cf1b779e7460a55c9299ebeb04b"
        : "7ca51c17ef8bd542ca5f0273672ec1a5";
    expectedMiniMd5 = strcmp(version->versionId, "fmtowns-en") == 0
        ? "a5a82d0bda4c6ac7d55f63a7b4ca3862"
        : "dcac9931a5a1f1fd5fbb99ebb89e68d0";
    dataDirectoryName = strcmp(version->versionId, "fmtowns-en") == 0
        ? "CDATA" : "CJDATA";
    otherDataDirectoryName = strcmp(version->versionId, "fmtowns-en") == 0
        ? "CJDATA" : "CDATA";
    /* A cache leaf may previously have been populated from the ZIP/RAR
     * release.  An extracted tree has no authenticated CUE/IMG owner, so
     * retaining those files would incorrectly bind stale archive CDDA to a
     * loose F31 launch. */
    if (FSP_JoinPath(destinationPath, sizeof(destinationPath), gameCacheDir,
                     "FMTOWNS.CUE")) {
        (void)remove(destinationPath);
    }
    if (FSP_JoinPath(destinationPath, sizeof(destinationPath), gameCacheDir,
                     "FMTOWNS.IMG")) {
        (void)remove(destinationPath);
    }
    /* The cache leaf is reused after archive staging. Remove only the stale
     * opposite-language bootstrap body, so the selected F31 package cannot
     * silently inherit a prior F31E/F31J MINI.DAT. */
    if (FSP_JoinPath(destinationDataDirectory,
                     sizeof(destinationDataDirectory), gameCacheDir,
                     otherDataDirectoryName) &&
        FSP_JoinPath(destinationPath, sizeof(destinationPath),
                     destinationDataDirectory, "MINI.DAT")) {
        (void)remove(destinationPath);
    }
    if (!FSP_JoinPath(destinationPath, sizeof(destinationPath), gameCacheDir,
                      "GRAPHICS.DAT") ||
        !m12_copy_file_to_path(version->matchedPath, destinationPath) ||
        !m12_file_md5_hex(destinationPath, md5) ||
        strcmp(md5, version->matchedMd5) != 0 ||
        !FSP_JoinPath(sourcePath, sizeof(sourcePath), dataDirectory,
                      "DUNGEON.DAT") ||
        !FSP_JoinPath(destinationPath, sizeof(destinationPath), gameCacheDir,
                      "DUNGEON.DAT") ||
        !m12_copy_file_to_path(sourcePath, destinationPath) ||
        !m12_file_md5_hex(destinationPath, md5) ||
        strcmp(md5, expectedDungeonMd5) != 0) {
        return 0;
    }
    /* STARTUP1.C F0435 consumes the language-owned CDATA/CJDATA/MINI.DAT
     * after the selected CHTWE/CHTWJ program has passed its handoff gate.
     * A loose cache without that original save body can draw a title but
     * cannot own the C06 editor or Prison start state. Preserve the retail
     * path instead of flattening MINI.DAT beside the DAT pair: the F31
     * handoff resolves the original nested name. */
    if (!FSP_JoinPath(sourcePath, sizeof(sourcePath), dataDirectory,
                      "MINI.DAT") ||
        !FSP_JoinPath(destinationDataDirectory,
                      sizeof(destinationDataDirectory), gameCacheDir,
                      dataDirectoryName) ||
        !FSP_CreateDirectoryRecursive(destinationDataDirectory) ||
        !FSP_JoinPath(destinationPath, sizeof(destinationPath),
                      destinationDataDirectory, "MINI.DAT") ||
        !m12_copy_file_to_path(sourcePath, destinationPath) ||
        !m12_file_md5_hex(destinationPath, md5) ||
        strcmp(md5, expectedMiniMd5) != 0) {
        return 0;
    }
    for (i = 0U; rootFiles[i] != NULL; ++i) {
        if (!FSP_JoinPath(sourcePath, sizeof(sourcePath), discRoot,
                          rootFiles[i]) ||
            !FSP_JoinPath(destinationPath, sizeof(destinationPath), gameCacheDir,
                          rootFiles[i]) ||
            !FSP_FileExists(sourcePath) ||
            !m12_copy_file_to_path(sourcePath, destinationPath)) {
            return 0;
        }
    }
    if (!FSP_JoinPath(portraitDirectory, sizeof(portraitDirectory), discRoot,
                      "PORTRAIT") ||
        !FSP_JoinPath(destinationPortraitDirectory,
                      sizeof(destinationPortraitDirectory), gameCacheDir,
                      "PORTRAIT") ||
        !FSP_CreateDirectoryRecursive(destinationPortraitDirectory)) {
        return 0;
    }
    for (i = 0U; portraitFiles[i] != NULL; ++i) {
        if (!FSP_JoinPath(sourcePath, sizeof(sourcePath), portraitDirectory,
                          portraitFiles[i]) ||
            !FSP_JoinPath(destinationPath, sizeof(destinationPath),
                          destinationPortraitDirectory, portraitFiles[i]) ||
            !FSP_FileExists(sourcePath) ||
            !m12_copy_file_to_path(sourcePath, destinationPath)) {
            return 0;
        }
    }
    return 1;
}

#if defined(FIRESTAFF_DEVELOPMENT_MEDIA_EXTRACTION)
static int m12_materialize_csb_fmtowns_runtime_cache(
    M12_AssetStatus* status, int gameIndex,
    const M12_AssetVersionStatus* version, const char* gameCacheDir,
    int publishRequiredPaths) {
    const char* separator;
    char archivePath[M12_ASSET_DATA_DIR_CAPACITY];
    const char* selectedDirectory;
    char imagePath[M12_ASSET_DATA_DIR_CAPACITY] = {0};
    char cachedImagePath[M12_ASSET_DATA_DIR_CAPACITY];
    char cachedCuePath[M12_ASSET_DATA_DIR_CAPACITY];
    unsigned char* cueBytes = NULL;
    size_t cueSize = 0U;
    CSB_V1_FmtownsCdLayout layout;
    CSB_V1_FmtownsCddaLayout cdda;
    int i;
    if (!status || !gameCacheDir) return 0;
    if (!version || !version->versionId ||
        (strcmp(version->versionId, "fmtowns-en") != 0 &&
         strcmp(version->versionId, "fmtowns-ja") != 0)) return 0;
    separator = strstr(version->matchedPath, "::");
    if (!separator || (size_t)(separator - version->matchedPath) >= sizeof(archivePath)) {
        return 0;
    }
    memcpy(archivePath, version->matchedPath,
           (size_t)(separator - version->matchedPath));
    archivePath[separator - version->matchedPath] = '\0';
    selectedDirectory = strcmp(version->versionId, "fmtowns-en") == 0
        ? "CDATA" : "CJDATA";
    if (!m12_csb_fmtowns_archive_stage(archivePath, gameCacheDir, imagePath,
                                        sizeof(imagePath), &layout)) return 0;
    if (!FSP_JoinPath(cachedImagePath, sizeof(cachedImagePath), gameCacheDir,
                      "FMTOWNS.IMG") ||
        !FSP_JoinPath(cachedCuePath, sizeof(cachedCuePath), gameCacheDir,
                      "FMTOWNS.CUE")) {
        remove(imagePath);
        return 0;
    }
    /* ReDMCSB ANIM.C F2275 lines 2243-2248 consumes TD/TR during playback.
     * Keep this exact media pair alive for M11 instead of throwing away the
     * source audio after extracting only the ISO files. */
    remove(cachedCuePath);
    if (!m12_csb_fmtowns_archive_extract_cue(archivePath, cachedCuePath) ||
        !m12_read_file_bytes(cachedCuePath, &cueBytes, &cueSize) ||
        csb_v1_fmtowns_cdda_parse_cue((const char*)cueBytes, cueSize, &cdda) != 0 ||
        !cdda.valid ||
        cdda.track_count != (int)CSB_FMTOWNS_CD_CDDA_TRACK_COUNT) {
        free(cueBytes);
        remove(cachedCuePath);
        remove(imagePath);
        return 0;
    }
    free(cueBytes);
    /* This cache leaf is shared by the selected CSB release.  The regular
     * archive materializer removes an optional member that is absent from the
     * current package, but the FM Towns path returns after extracting its CD
     * inventory.  Remove these hash-pinned Amiga-only title sidecars here so
     * a previous Amiga scan cannot pair TITL.DAT/ENDA.DAT/KAOS.FTL/SWSH.FTL
     * with CDATA or CJDATA GRAPHICS.DAT.  Greatstone's per-platform catalog
     * and ReDMCSB's distinct Amiga animation path make that combination
     * invalid source media, not a useful fallback. */
    {
        static const char* const amigaOnlySidecars[] = {
            "TITL.DAT", "ENDA.DAT", "KAOS.FTL", "SWSH.FTL"
        };
        size_t sidecarIndex;
        for (sidecarIndex = 0U;
             sidecarIndex < sizeof(amigaOnlySidecars) / sizeof(amigaOnlySidecars[0]);
             ++sidecarIndex) {
            char stalePath[M12_ASSET_DATA_DIR_CAPACITY];
            if (FSP_JoinPath(stalePath, sizeof(stalePath), gameCacheDir,
                             amigaOnlySidecars[sidecarIndex])) {
                (void)remove(stalePath);
            }
        }
    }
    for (i = 0; i < 2; ++i) {
        const char* name = i == 0 ? "GRAPHICS.DAT" : "DUNGEON.DAT";
        char outPath[M12_ASSET_DATA_DIR_CAPACITY];
        const CSB_V1_FmtownsCdFile* entry;
        if (!FSP_JoinPath(outPath, sizeof(outPath), gameCacheDir, name) ||
            !(entry = csb_v1_fmtowns_cd_find(&layout, selectedDirectory, name)) ||
            csb_v1_fmtowns_cd_extract_file_to_path(imagePath, &layout, entry,
                                                    outPath) != 0) {
            remove(cachedCuePath);
            remove(imagePath);
            return 0;
        }
        if (publishRequiredPaths) {
            for (int requiredIndex = 0;
                 requiredIndex < (int)status->requiredFileCounts[gameIndex];
                 ++requiredIndex) {
                M12_AssetRequiredFileStatus* required =
                    &status->requiredFiles[gameIndex][requiredIndex];
                if ((i == 0 && strcmp(required->roleId, "graphics") == 0) ||
                    (i == 1 && strcmp(required->roleId, "dungeon") == 0)) {
                    snprintf(required->matchedPath, sizeof(required->matchedPath),
                             "%s", outPath);
                }
            }
        }
    }
    for (i = 0; i < layout.file_count; ++i) {
        const CSB_V1_FmtownsCdFile* entry = &layout.files[i];
        char parent[M12_ASSET_DATA_DIR_CAPACITY];
        char outPath[M12_ASSET_DATA_DIR_CAPACITY];
        if (entry->is_directory || entry->name[0] == '\0' ||
            strcmp(entry->name, ".") == 0 || strcmp(entry->name, "..") == 0 ||
            strchr(entry->name, '/') != NULL || strchr(entry->name, '\\') != NULL ||
            (entry->parent[0] != '\0' &&
             (strcmp(entry->parent, ".") == 0 || strcmp(entry->parent, "..") == 0 ||
              strchr(entry->parent, '/') != NULL || strchr(entry->parent, '\\') != NULL))) {
            continue;
        }
        if (entry->parent[0] != '\0') {
            if (!FSP_JoinPath(parent, sizeof(parent), gameCacheDir, entry->parent) ||
                !FSP_CreateDirectoryRecursive(parent) ||
                !FSP_JoinPath(outPath, sizeof(outPath), parent, entry->name)) {
                remove(cachedCuePath);
                remove(imagePath);
                return 0;
            }
        } else if (!FSP_JoinPath(outPath, sizeof(outPath), gameCacheDir, entry->name)) {
            remove(cachedCuePath);
            remove(imagePath);
            return 0;
        }
        if (csb_v1_fmtowns_cd_extract_file_to_path(imagePath, &layout, entry,
                                                    outPath) != 0) {
            remove(cachedCuePath);
            remove(imagePath);
            return 0;
        }
    }
    /* Commit only after the entire ISO inventory was copied.  The staged
     * image and cache target share Firestaff's private directory, so rename
     * is atomic and no user-media directory is ever used as scratch space. */
    remove(cachedImagePath);
    if (rename(imagePath, cachedImagePath) != 0) {
        remove(cachedCuePath);
        remove(imagePath);
        return 0;
    }
    return 1;
}
#endif

static int m12_prepare_runtime_media_owner(M12_AssetStatus* status,
                                           int gameIndex) {
    const char* gameId;
    char userDataDir[M12_ASSET_DATA_DIR_CAPACITY];
    char cacheRoot[M12_ASSET_DATA_DIR_CAPACITY];
    char gameCacheDir[M12_ASSET_DATA_DIR_CAPACITY];
    char optionalSeedPath[M12_ASSET_DATA_DIR_CAPACITY];
    const M12_AssetVersionStatus* selectedVersion = NULL;
    size_t i;
    int needsRuntimeCache = 0;
    if (!status || gameIndex < 0 || gameIndex >= M12_ASSET_GAME_COUNT) {
        return 1;
    }
#if !defined(FIRESTAFF_DEVELOPMENT_MEDIA_EXTRACTION)
    /* Never unpack or copy game data during a normal Firestaff run.  Keep
     * the original directory/archive as the runtime owner.  A format whose
     * launcher has no native packed-reader must fail its launch gate rather
     * than silently receiving synthetic asset-cache files. */
    {
        const M12_AssetVersionStatus* version =
            m12_first_matched_version(status, gameIndex);
        /* The PC-DOS archive reader verifies data/GRAPHICS.DAT and
         * data/DUNGEON.DAT in RAM before publishing virtual paths. It has
         * the same no-extraction runtime contract as FM Towns, Amiga and
         * Macintosh; unknown virtual pairs remain closed below. */
        if (version && strcmp(g_games[gameIndex].gameId, "dm2") == 0 &&
            m12_path_is_virtual_asset(version->matchedPath) &&
            !m12_dm2_virtual_path_has_native_owner(version)) {
            return 0;
        }
    }
    return m12_publish_source_runtime_root(status, gameIndex);
#endif
    gameId = g_games[gameIndex].gameId;
    optionalSeedPath[0] = '\0';
    if (!m12_game_uses_flat_dat_runtime(gameId) ||
        !M12_AssetStatus_GameAvailable(status, gameId)) {
        return 1;
    }
    for (i = 0U; i < status->requiredFileCounts[gameIndex]; ++i) {
        if (m12_required_file_needs_runtime_cache(status,
                                                  gameIndex,
                                                  &status->requiredFiles[gameIndex][i])) {
            needsRuntimeCache = 1;
            break;
        }
    }
    if (!needsRuntimeCache) {
        return 1;
    }
    if (strcmp(gameId, "dm2") == 0) {
        const M12_AssetVersionStatus* version =
            m12_first_matched_version(status, gameIndex);
        /* FM Towns and Amiga own their original container in bounded RAM.
         * They need no cache and retain their selected virtual provenance. */
        if (version && version->versionId &&
            (strcmp(version->versionId, "fmtowns-ja") == 0 ||
             strcmp(version->versionId, "amiga-en") == 0) &&
            m12_path_is_virtual_asset(version->matchedPath)) {
            return 1;
        }
        /* PC-DOS ZIP/ISO media has no equivalent in-memory runtime owner
         * yet. A renamed loose pair also stays closed rather than being
         * copied to asset-cache/dm2 under canonical filenames. The matched
         * source paths remain diagnostic evidence and M12 marks this launch
         * unavailable below. */
#ifdef FIRESTAFF_ASSET_STATUS_TESTING
        /* The validator hash-scan fixture deliberately uses synthetic bytes
         * under renamed filenames.  Its contract is discovery evidence, not
         * a bootable DM2 cache, so keep the required-file result available in
         * the test build without weakening the production launch gate. */
        if (status->requiredFileCounts[gameIndex] > 0U) {
            int allLoose = 1;
            for (i = 0U; i < status->requiredFileCounts[gameIndex]; ++i) {
                if (!status->requiredFiles[gameIndex][i].matched ||
                    m12_path_is_virtual_asset(
                        status->requiredFiles[gameIndex][i].matchedPath)) {
                    allLoose = 0;
                    break;
                }
            }
            if (allLoose) {
                return 1;
            }
        }
#endif
        return 0;
    }
    if (!FSP_GetUserDataDir(userDataDir, sizeof(userDataDir)) ||
        !FSP_JoinPath(cacheRoot, sizeof(cacheRoot), userDataDir, "asset-cache") ||
        !FSP_JoinPath(gameCacheDir, sizeof(gameCacheDir), cacheRoot, gameId) ||
        !FSP_CreateDirectoryRecursive(gameCacheDir)) {
        return 0;
    }
    {
        selectedVersion = m12_first_matched_version(status, gameIndex);
        /* Required rows identify the package that the launch gate actually
         * admitted.  Catalogue order is not a package selector: a broad CSB
         * root may contain Amiga, Atari and FM Towns editions at once.
         * Prefer the matched edition whose GRAPHICS.DAT identity owns the
         * required graphics row before materializing a flat runtime cache.
         * This keeps direct --platform fm-towns launches on their verified
         * F31E/F31J pair instead of trying to cache an earlier Amiga row.
         * ReDMCSB COMPILE.H 199-243 separates these media families. */
        if (strcmp(gameId, "csb") == 0) {
            const M12_AssetRequiredFileStatus* graphics = NULL;
            for (i = 0U; i < status->requiredFileCounts[gameIndex]; ++i) {
                const M12_AssetRequiredFileStatus* candidate =
                    &status->requiredFiles[gameIndex][i];
                if (candidate->matched && candidate->roleId &&
                    strcmp(candidate->roleId, "graphics") == 0 &&
                    candidate->matchedHash[0] != '\0') {
                    graphics = candidate;
                    break;
                }
            }
            if (graphics) {
                for (i = 0U; i < g_games[gameIndex].versionCount; ++i) {
                    const M12_AssetVersionStatus* candidate =
                        &status->versions[gameIndex][i];
                    if (candidate->matched &&
                        strcmp(candidate->matchedMd5,
                               graphics->matchedHash) == 0) {
                        selectedVersion = candidate;
                        break;
                    }
                }
            }
        }
        if (strcmp(gameId, "dm1") == 0 && selectedVersion &&
            m12_path_is_virtual_asset(selectedVersion->matchedPath)) {
            /* M11's DM1 readers consume PC, Atari, Amiga and FM Towns
             * archive members through bounded RAM.  Keep the original
             * container as the handoff owner for every authenticated DM1
             * edition; copying only GRAPHICS/DUNGEON into asset-cache would
             * both lose sibling provenance and violate no-extraction media
             * handling. */
            if (!m12_source_runtime_root(selectedVersion->matchedPath,
                                         status->runtimeDataDirs[gameIndex],
                                         sizeof(status->runtimeDataDirs[gameIndex]))) {
                return 0;
            }
            return 1;
        }
        if (strcmp(gameId, "csb") == 0 && selectedVersion &&
            m12_path_is_virtual_asset(selectedVersion->matchedPath)) {
            /* CSB's boot profile owns bounded virtual readers for the
             * selected GRAPHICS/DUNGEON pair and archive-backed sidecars.
             * Keep every authenticated Atari, Amiga and FM Towns container
             * as the runtime root; do not manufacture a flattened cache
             * tree merely because the original medium is nested. */
            if (!m12_source_runtime_root(selectedVersion->matchedPath,
                                         status->runtimeDataDirs[gameIndex],
                                         sizeof(status->runtimeDataDirs[gameIndex]))) {
                return 0;
            }
            return 1;
        }
        if (strcmp(gameId, "csb") == 0 && selectedVersion &&
            selectedVersion->versionId &&
            (strcmp(selectedVersion->versionId, "fmtowns-en") == 0 ||
             strcmp(selectedVersion->versionId, "fmtowns-ja") == 0) &&
            !m12_path_is_virtual_asset(selectedVersion->matchedPath)) {
            /* A directly extracted original ISO keeps GRAPHICS.DAT in
             * CDATA/CJDATA but owns F31E/F31J, TITLE.ANM and PORTRAIT at the
             * disc root.  Materialize one selected language package instead
             * of returning that shared root: otherwise F31E is rediscovered
             * ahead of a selected F31J. */
            if (m12_materialize_csb_fmtowns_loose_runtime_cache(
                    selectedVersion, gameCacheDir)) {
                m12_copy_string(status->runtimeDataDirs[gameIndex],
                                sizeof(status->runtimeDataDirs[gameIndex]), cacheRoot);
                return 1;
            }
            return 0;
        }
    }
    for (i = 0U; i < status->requiredFileCounts[gameIndex]; ++i) {
        M12_AssetRequiredFileStatus* fileStatus = &status->requiredFiles[gameIndex][i];
        char outPath[M12_ASSET_DATA_DIR_CAPACITY];
        const char* cacheLeaf = m12_required_runtime_cache_leaf(gameId, fileStatus);
        if (!fileStatus->matched || !fileStatus->label ||
            !cacheLeaf ||
            !FSP_JoinPath(outPath, sizeof(outPath), gameCacheDir, cacheLeaf)) {
            return 0;
        }
        if (optionalSeedPath[0] == '\0' && fileStatus->matchedPath[0] != '\0') {
            m12_copy_string(optionalSeedPath, sizeof(optionalSeedPath), fileStatus->matchedPath);
        }
        if (!m12_materialize_required_file(fileStatus, outPath)) {
            return 0;
        }
        m12_copy_string(fileStatus->sourcePath,
                        sizeof(fileStatus->sourcePath),
                        fileStatus->matchedPath);
        m12_copy_string(fileStatus->matchedPath, sizeof(fileStatus->matchedPath), outPath);
        /* Keep the version match as provenance for the original asset.  The
         * required-file row is the runtime contract and may point at the
         * materialized cache leaf; replacing the version path would hide the
         * archive entry that was hash-verified during discovery. */
    }
    if (strcmp(gameId, "dm1") == 0 && optionalSeedPath[0] != '\0') {
        /* ReDMCSB boot order needs SWOOSH.C -> TITLE.C before ENTRANCE.C.
         * When required DM1 files came from ZIP/ISO virtual paths, M11 later
         * opens ordinary files under asset-cache/dm1/.  Bring optional TITLE
         * and SWOOSH siblings across too so full original startup graphics do
         * not silently degrade to only GRAPHICS.DAT C001 or no FTL logo. */
        m12_materialize_dm1_startup_optional_cache(optionalSeedPath, gameCacheDir);
    }
    if (strcmp(gameId, "csb") == 0 && optionalSeedPath[0] != '\0') {
        /* ReDMCSB: ENTRANCE.C C201 can request the bonus dungeon, and the
         * CSB utility path uses HCSB.HTC-family sidecar data. Runtime code
         * opens ordinary paths under asset-cache/csb/, so archive-backed CSB
         * launches must carry these startup/utility siblings with GRAPHICS.DAT. */
        m12_materialize_csb_startup_optional_cache(
            optionalSeedPath, gameCacheDir,
            selectedVersion && selectedVersion->versionId &&
            (strcmp(selectedVersion->versionId, "amiga31-multi") == 0 ||
             strcmp(selectedVersion->versionId, "amiga35-en") == 0 ||
             strcmp(selectedVersion->versionId, "amiga35-multi") == 0)
                ? selectedVersion->versionId : NULL,
            selectedVersion && selectedVersion->versionId &&
            strncmp(selectedVersion->versionId, "st20-21-", 8) == 0);
    }
    m12_copy_string(status->runtimeDataDirs[gameIndex],
                    sizeof(status->runtimeDataDirs[gameIndex]),
                    cacheRoot);
    return 1;
}

static void m12_refresh_v22_modern_asset_status(M12_AssetStatus* status) {
    if (!status) {
        return;
    }
    /* V2.2 Modern Graphics asset pack detection.
     * Set up the manifest path relative to the resolved data dir and query
     * whether the modern asset pack is installed. The result is stored in
     * both g_v22_modern_assets_installed (module state, used by the
     * fallback chain) and status->v22_modern_assets_installed (caller-visible
     * struct field, used by the launcher UI to show "(not installed)"). */
    m11_v22_set_manifest_path(status->dataDir);
    {
        int installed = m11_v22_modern_assets_available();
        status->v22_modern_assets_installed = installed;
        m11_v22_set_installed(installed);
    }
}

static int m12_publish_direct_theron_match(
    M12_AssetStatus* status,
    const char matchedPath[M12_ASSET_DATA_DIR_CAPACITY],
    const char matchedMd5[M12_ASSET_MD5_CAPACITY],
    const char runtimeRoot[M12_ASSET_DATA_DIR_CAPACITY],
    int versionIndex,
    const char* configuredDataDir);

static void m12_publish_theron_campaign_media(
    M12_AssetStatus* status,
    const char* requestedMediaPath,
    const Theron_V1Track02CampaignMediaDiscoveryReceipt* media,
    const Theron_V1Track02CaptureTargetPlan* plan,
    int launchReady) {
    char runtimeRoot[M12_ASSET_DATA_DIR_CAPACITY];
    char legacyData[M12_ASSET_DATA_DIR_CAPACITY];
    int theronIndex = m12_game_index_from_id("theron");
    int versionIndex;
    int i;
    size_t requiredIndex;

    if (!status || !media || theronIndex < 0) return;
    memset(status, 0, sizeof(*status));
    FirestaffTheronMedia_Init(&status->theronMedia);
    status->theronCampaignMedia = *media;
    status->theronCampaignMediaLaunchReady = launchReady ? 1 : 0;
    if (launchReady && plan) {
        status->theronCampaignMediaPlan = *plan;
    }
    if (requestedMediaPath && requestedMediaPath[0] != '\0') {
        m12_copy_string(status->dataDir, sizeof(status->dataDir), requestedMediaPath);
    }
    if (media->candidate_path[0] &&
        FSP_ParentDir(runtimeRoot, sizeof(runtimeRoot), media->candidate_path)) {
        m12_copy_string(status->runtimeDataDirs[theronIndex],
                        sizeof(status->runtimeDataDirs[theronIndex]), runtimeRoot);
    }
    if (FSP_ResolveDataDir(legacyData, sizeof(legacyData), NULL)) {
        m12_copy_string(status->legacyFallbackDir, sizeof(status->legacyFallbackDir), legacyData);
    }
    for (i = 0; i < M12_ASSET_GAME_COUNT; ++i) {
        if (i != theronIndex) {
            m12_copy_string(status->runtimeDataDirs[i],
                            sizeof(status->runtimeDataDirs[i]), status->dataDir);
        }
    }
    m12_init_version_metadata(status);
    for (i = 0; i < M12_ASSET_GAME_COUNT; ++i) {
        m12_init_required_file_metadata(status, i);
    }
    if (!launchReady || !media->direct_media.payload_path[0] ||
        (versionIndex = m12_theron_version_index_for_md5(media->track02_md5)) < 0) {
        return;
    }
    status->versions[theronIndex][versionIndex].matched = 1;
    m12_copy_string(status->versions[theronIndex][versionIndex].matchedPath,
                    sizeof(status->versions[theronIndex][versionIndex].matchedPath),
                    media->direct_media.payload_path);
    m12_copy_string(status->versions[theronIndex][versionIndex].matchedMd5,
                    sizeof(status->versions[theronIndex][versionIndex].matchedMd5),
                    media->track02_md5);
    for (requiredIndex = 0U; requiredIndex < status->requiredFileCounts[theronIndex];
         ++requiredIndex) {
        M12_AssetRequiredFileStatus* required = &status->requiredFiles[theronIndex][requiredIndex];
        if (required->roleId && strcmp(required->roleId, "track02") == 0) {
            required->matched = 1;
            m12_copy_string(required->matchedPath, sizeof(required->matchedPath),
                            media->direct_media.payload_path);
            m12_copy_string(required->matchedHash, sizeof(required->matchedHash),
                            media->track02_md5);
        }
    }
    status->originalFileCandidateFound = 1;
    m12_apply_required_game_availability(status, theronIndex, 1);
    m12_classify_theron_media_path(status, media->candidate_path);
    /* Publishing the selected CUE/BIN campaign replaces the broad menu
     * inventory. Rebuild the raw IPL provenance from that same verified
     * Track 02 payload so M11 keeps its CUE pregap contract. */
    m12_refresh_theron_track02_loader_receipt(status);
}

/* A CloneCD ZIP has no standalone Track 02 member for the generic
 * hash finder. Resolve original packages through their CUE/CCD owner first,
 * then publish the same hash-verified virtual payload as a direct request. */
static int m12_scan_theron_original_zip(M12_AssetStatus *status,
    const char *root,const char *configured)
{
    if (!status) return 0;
    for (unsigned edition=0;edition<M12_THERON_ORIGINAL_ZIP_COUNT;edition++) {
        FirestaffTheronMediaStatus media;
        char md5[M12_ASSET_MD5_CAPACITY],directory[M12_ASSET_DATA_DIR_CAPACITY];
        int version=m12_find_theron_original_zip(root,edition,&media,md5,directory);
        if (version>=0 && m12_publish_direct_theron_match(status,media.track02_path,
                md5,directory,version,configured)) {
            status->theronMedia=media;
            return 1;
        }
    }
    return 0;
}

static int m12_scan_direct_theron_request(M12_AssetStatus* status,
                                          const char* requestedDataDir,
                                          const char* configuredDataDir) {
    char matchedPath[M12_ASSET_DATA_DIR_CAPACITY];
    char matchedMd5[M12_ASSET_MD5_CAPACITY];
    char runtimeRoot[M12_ASSET_DATA_DIR_CAPACITY];
    int versionIndex = -1;
    if (m12_scan_theron_original_zip(status,requestedDataDir,configuredDataDir))
        return 1;
    if (!status ||
        !m12_try_match_direct_theron_request(requestedDataDir,
                                             matchedPath,
                                             matchedMd5,
                                             runtimeRoot,
                                             &versionIndex) ||
        versionIndex < 0) {
        return 0;
    }
    return m12_publish_direct_theron_match(status,
                                           matchedPath,
                                           matchedMd5,
                                           runtimeRoot,
                                           versionIndex,
                                           configuredDataDir);
}

static int m12_publish_direct_theron_match(
    M12_AssetStatus* status,
    const char matchedPath[M12_ASSET_DATA_DIR_CAPACITY],
    const char matchedMd5[M12_ASSET_MD5_CAPACITY],
    const char runtimeRoot[M12_ASSET_DATA_DIR_CAPACITY],
    int versionIndex,
    const char* configuredDataDir) {
    char legacyData[M12_ASSET_DATA_DIR_CAPACITY];
    int theronIndex = m12_game_index_from_id("theron");
    int i;
    size_t requiredIndex;
    int requiredMatched = 0;
    if (!status || theronIndex < 0 || !matchedPath || !matchedMd5 ||
        !runtimeRoot ||
        versionIndex < 0) {
        return 0;
    }

    memset(status, 0, sizeof(*status));
    FirestaffTheronMedia_Init(&status->theronMedia);
    m12_copy_string(status->dataDir,
                    sizeof(status->dataDir),
                    (configuredDataDir && configuredDataDir[0] != '\0')
                        ? configuredDataDir
                        : runtimeRoot);
    if (FSP_ResolveDataDir(legacyData, sizeof(legacyData), NULL)) {
        m12_copy_string(status->legacyFallbackDir,
                        sizeof(status->legacyFallbackDir),
                        legacyData);
    }
    for (i = 0; i < M12_ASSET_GAME_COUNT; ++i) {
        m12_copy_string(status->runtimeDataDirs[i],
                        sizeof(status->runtimeDataDirs[i]),
                        status->dataDir);
    }
    m12_init_version_metadata(status);
    for (i = 0; i < M12_ASSET_GAME_COUNT; ++i) {
        m12_init_required_file_metadata(status, i);
    }
    status->versions[theronIndex][versionIndex].matched = 1;
    m12_copy_string(status->versions[theronIndex][versionIndex].matchedPath,
                    sizeof(status->versions[theronIndex][versionIndex].matchedPath),
                    matchedPath);
    m12_copy_string(status->versions[theronIndex][versionIndex].matchedMd5,
                    sizeof(status->versions[theronIndex][versionIndex].matchedMd5),
                    matchedMd5);
    m12_copy_string(status->runtimeDataDirs[theronIndex],
                    sizeof(status->runtimeDataDirs[theronIndex]),
                    runtimeRoot);
    status->originalFileCandidateFound = 1;
    for (requiredIndex = 0U;
         requiredIndex < status->requiredFileCounts[theronIndex];
         ++requiredIndex) {
        M12_AssetRequiredFileStatus* required =
            &status->requiredFiles[theronIndex][requiredIndex];
        if (required->roleId && strcmp(required->roleId, "track02") == 0) {
            required->matched = 1;
            requiredMatched = 1;
            m12_copy_string(required->matchedPath,
                            sizeof(required->matchedPath),
                            matchedPath);
            m12_copy_string(required->matchedHash,
                            sizeof(required->matchedHash),
                            matchedMd5);
        }
    }
    m12_apply_required_game_availability(status, theronIndex, requiredMatched);
    if (!m12_prepare_runtime_media_owner(status, theronIndex)) {
        m12_apply_required_game_availability(status, theronIndex, 0);
        return 0;
    }
    /* The generic runtime-root publisher derives a directory from the
     * virtual IMG slice. Preserve the explicitly selected CCD as owner. */
    if (configuredDataDir && !strcmp(matchedMd5,THERON_TRACK02_MD5_US_CLONECD_BIN)) {
        const char *ext=strrchr(configuredDataDir,'.');
        if (ext && strlen(ext)==4 &&
            (ext[1]=='c' || ext[1]=='C') && (ext[2]=='c' || ext[2]=='C') &&
            (ext[3]=='d' || ext[3]=='D'))
            m12_copy_string(status->runtimeDataDirs[theronIndex],
                sizeof(status->runtimeDataDirs[theronIndex]),configuredDataDir);
    }
    m12_refresh_nexus_bpk_trailer_metadata(status, NULL, 0U);
    {
        /* Prefer the strict CUE that declares the hash-verified payload
         * (provenance match in the payload's own directory, then the
         * configured root); fall back to classifying the payload itself.
         * The direct-launch publish path used to skip the cue-pair stage
         * and lost CUE provenance for raw Track 02 payloads. */
        const char* payload =
            status->versions[theronIndex][versionIndex].matchedPath;
        char parent[M12_ASSET_DATA_DIR_CAPACITY];
        int paired = 0;
        /* A direct CUE request is materialized to the user's cache before
         * catalogue publication. Rebind its original CUE only after checking
         * that the declared Track 02 still hashes to the selected catalogue
         * identity; the cache path itself cannot be used to rediscover its
         * source package. */
        if (configuredDataDir && configuredDataDir[0] != '\0') {
            const char* configured_extension = strrchr(configuredDataDir, '.');
            if (configured_extension &&
                m12_ascii_equals_ignore_case(configured_extension, ".cue")) {
                Theron_V1Track02RawMediaIntakeReceipt source_intake;
                FirestaffTheronMediaStatus source_media;
                if (theron_v1_track02_raw_media_intake_discover(
                        configuredDataDir, &source_intake) &&
                    source_intake.status == THERON_V1_TRACK02_MEDIA_INTAKE_READY &&
                    strcmp(source_intake.track02_md5, matchedMd5) == 0 &&
                    FirestaffTheronMedia_ClassifyPath(
                        configuredDataDir, &source_media) == 0 &&
                    source_media.paired_track01_track02 &&
                    source_media.has_valid_track02_mode1) {
                    m12_copy_string(source_media.track02_path,
                                    sizeof(source_media.track02_path), payload);
                    m12_copy_string(source_media.candidate_path,
                                    sizeof(source_media.candidate_path), payload);
                    status->theronMedia = source_media;
                    paired = 1;
                }
            }
        }
        /* A selected archive is itself the CUE package owner.  Its Track 02
         * path is virtual, so the directory-only CUE search below cannot
         * discover it; classify the archive directly before trying loose
         * sibling files. */
        if (!paired && configuredDataDir && configuredDataDir[0] != '\0' &&
            FirestaffTheronMedia_ClassifyPath(configuredDataDir,
                                              &status->theronMedia) == 0 &&
            strcmp(status->theronMedia.track02_path, payload) == 0) {
            paired = 1;
        }
        if (FSP_ParentDir(parent, sizeof(parent), payload)) {
            paired = paired || FirestaffTheronMedia_FindCuePairForTrack02(
                         parent, payload, &status->theronMedia) == 0;
        }
        if (!paired && configuredDataDir && configuredDataDir[0] != '\0') {
            paired = FirestaffTheronMedia_FindCuePairForTrack02(
                         configuredDataDir, payload, &status->theronMedia) == 0;
        }
        if (!paired) {
            m12_classify_theron_media_path(status, payload);
        }
    }
    m12_refresh_v22_modern_asset_status(status);
    return 1;
}

static int m12_scan_theron_arbitrary_direct_launch_root(
    M12_AssetStatus* status,
    const char* requestedDataDir) {
    char matchedPath[M12_ASSET_DATA_DIR_CAPACITY];
    char matchedMd5[M12_ASSET_MD5_CAPACITY];
    char runtimeRoot[M12_ASSET_DATA_DIR_CAPACITY];
    size_t i;
    if (!status || !requestedDataDir || requestedDataDir[0] == '\0' ||
        !FSP_DirExists(requestedDataDir) ||
        m12_path_is_theron_specific_dir(requestedDataDir)) {
        return 0;
    }
    for (i = 0U; i < sizeof(g_theronVersions) / sizeof(g_theronVersions[0]); ++i) {
        if (m12_try_match_version(requestedDataDir,
                                  &g_theronVersions[i],
                                  matchedPath,
                                  matchedMd5) &&
            m12_derive_theron_runtime_root_for_file(matchedPath,
                                                    runtimeRoot)) {
            return m12_publish_direct_theron_match(status,
                                                   matchedPath,
                                                   matchedMd5,
                                                   runtimeRoot,
                                                   (int)i,
                                                   requestedDataDir);
        }
    }
    return 0;
}

static int m12_scan_direct_nexus_request(M12_AssetStatus* status,
                                         const char* requestedDataDir,
                                         const char* configuredDataDir) {
    char matchedPath[M12_ASSET_DATA_DIR_CAPACITY];
    char matchedMd5[M12_ASSET_MD5_CAPACITY];
    char runtimeRoot[M12_ASSET_DATA_DIR_CAPACITY];
    char legacyData[M12_ASSET_DATA_DIR_CAPACITY];
    int nexusIndex = m12_game_index_from_id("nexus");
    int versionIndex = -1;
    int i;
    size_t requiredIndex;
    int requiredMatched = 0;
    if (!status || nexusIndex < 0 ||
        !m12_try_match_direct_nexus_request(requestedDataDir,
                                            matchedPath,
                                            matchedMd5,
                                            runtimeRoot,
                                            &versionIndex) ||
        versionIndex < 0) {
        return 0;
    }

    memset(status, 0, sizeof(*status));
    FirestaffTheronMedia_Init(&status->theronMedia);
    m12_copy_string(status->dataDir,
                    sizeof(status->dataDir),
                    (configuredDataDir && configuredDataDir[0] != '\0')
                        ? configuredDataDir
                        : runtimeRoot);
    if (FSP_ResolveDataDir(legacyData, sizeof(legacyData), NULL)) {
        m12_copy_string(status->legacyFallbackDir,
                        sizeof(status->legacyFallbackDir),
                        legacyData);
    }
    for (i = 0; i < M12_ASSET_GAME_COUNT; ++i) {
        m12_copy_string(status->runtimeDataDirs[i],
                        sizeof(status->runtimeDataDirs[i]),
                        status->dataDir);
    }
    m12_init_version_metadata(status);
    for (i = 0; i < M12_ASSET_GAME_COUNT; ++i) {
        m12_init_required_file_metadata(status, i);
    }
    status->versions[nexusIndex][versionIndex].matched = 1;
    m12_copy_string(status->versions[nexusIndex][versionIndex].matchedPath,
                    sizeof(status->versions[nexusIndex][versionIndex].matchedPath),
                    matchedPath);
    m12_copy_string(status->versions[nexusIndex][versionIndex].matchedMd5,
                    sizeof(status->versions[nexusIndex][versionIndex].matchedMd5),
                    matchedMd5);
    m12_copy_string(status->runtimeDataDirs[nexusIndex],
                    sizeof(status->runtimeDataDirs[nexusIndex]),
                    runtimeRoot);
    status->originalFileCandidateFound = 1;
    for (requiredIndex = 0U;
         requiredIndex < status->requiredFileCounts[nexusIndex];
         ++requiredIndex) {
        M12_AssetRequiredFileStatus* required =
            &status->requiredFiles[nexusIndex][requiredIndex];
        if (required->roleId && strcmp(required->roleId, "data") == 0) {
            required->matched = 1;
            requiredMatched = 1;
            m12_copy_string(required->matchedPath,
                            sizeof(required->matchedPath),
                            matchedPath);
            m12_copy_string(required->matchedHash,
                            sizeof(required->matchedHash),
                            matchedMd5);
        }
    }
    m12_apply_required_game_availability(status, nexusIndex, requiredMatched);
    m12_refresh_nexus_bpk_trailer_metadata(status, NULL, 0U);
    m12_refresh_v22_modern_asset_status(status);
    return 1;
}

static void m12_publish_rejected_direct_nexus_cue(
    M12_AssetStatus* status,
    const char* cuePath) {
    int nexusIndex = m12_game_index_from_id("nexus");
    int gameIndex;
    if (!status || nexusIndex < 0) return;
    memset(status, 0, sizeof(*status));
    FirestaffTheronMedia_Init(&status->theronMedia);
    m12_scan_progress_init(&status->scanProgress);
    m12_copy_string(status->dataDir, sizeof(status->dataDir), cuePath);
    for (gameIndex = 0; gameIndex < M12_ASSET_GAME_COUNT; ++gameIndex) {
        m12_copy_string(status->runtimeDataDirs[gameIndex],
                        sizeof(status->runtimeDataDirs[gameIndex]), cuePath);
    }
    m12_init_version_metadata(status);
    for (gameIndex = 0; gameIndex < M12_ASSET_GAME_COUNT; ++gameIndex) {
        m12_init_required_file_metadata(status, gameIndex);
    }
    m12_apply_required_game_availability(status, nexusIndex, 0);
    m12_scan_progress_finish(status, 1, 0);
}

static int m12_scan_explicit_file_request(M12_AssetStatus* status,
                                          const char* requestedDataDir,
                                          const M12_AssetStatusScanOptions* options) {
    char parent[M12_ASSET_DATA_DIR_CAPACITY];
    char legacyData[M12_ASSET_DATA_DIR_CAPACITY];
#ifndef FIRESTAFF_ASSET_STATUS_TESTING
    M12_AssetRequiredFileStatus dm1RejectedFiles[M12_ASSET_MAX_REQUIRED_FILES_PER_GAME];
    size_t dm1RejectedCount = 0U;
#endif
    int i;
    if (!status || !requestedDataDir || !FSP_FileExists(requestedDataDir)) {
        return 0;
    }
#ifndef FIRESTAFF_ASSET_STATUS_TESTING
    /* A single archive is a media selection, not permission to scan siblings.
     * Reuse the complete game-specific owners before the generic file fallback. */
    if (m12_ascii_equals_ignore_case(strrchr(requestedDataDir, '.'), ".zip") ||
        m12_dm1_explicit_disk(requestedDataDir)) {
        static const char* const games[] = {"dm2", "dm1", "csb"};
        size_t g;
        for (g = 0u; g < sizeof(games) / sizeof(games[0]); ++g) {
            /* Keep CSB's existing raw-disk discovery available too. The
             * ownership check below still rejects neighboring packages. */
            M12_AssetStatus_ScanGameWithOptions(status, requestedDataDir, games[g], options);
            size_t n = strlen(requestedDataDir);
            int index = m12_game_index_from_id(games[g]);
            int owned = 0;
            size_t v;
            if (status->scanProgress.cancelled || status->scanProgress.cancelRequested ||
                (options && options->cancelFlag && *options->cancelFlag)) return 1;
            /* A source-specific scan may inspect a preservation package's
             * parent. Retain every edition from this selected ZIP only. */
            for (v = 0u; v < g_games[index].versionCount; ++v) {
                M12_AssetVersionStatus* version = &status->versions[index][v];
                if (version->matched &&
                    strncmp(version->matchedPath, requestedDataDir, n) == 0 &&
                    strncmp(version->matchedPath + n, "::", 2u) == 0) {
                    owned = 1;
                } else {
                    version->matched = 0;
                    version->matchedPath[0] = '\0';
                    version->matchedMd5[0] = '\0';
                }
            }
            /* Keep verified DM1 failure evidence while checking whether
             * another game can actually launch this selected archive. */
            if (strcmp(games[g], "dm1") == 0 && !status->dm1Available &&
                status->requiredFileCounts[index] <= M12_ASSET_MAX_REQUIRED_FILES_PER_GAME) {
                for (v = 0U; v < status->requiredFileCounts[index]; ++v) {
                    const M12_AssetRequiredFileStatus* file = &status->requiredFiles[index][v];
                    const char* path = file->sourcePath[0] ? file->sourcePath : file->matchedPath;
                    if (file->roleId && strcmp(file->roleId, "graphics") == 0 && file->matched &&
                        m12_dm1_loose_dungeon_md5(file->matchedHash) &&
                        (strcmp(path, requestedDataDir) == 0 ||
                         (strncmp(path, requestedDataDir, n) == 0 && strncmp(path + n, "::", 2U) == 0))) {
                        dm1RejectedCount = status->requiredFileCounts[index];
                        memcpy(dm1RejectedFiles, status->requiredFiles[index],
                               dm1RejectedCount * sizeof(*dm1RejectedFiles));
                        break;
                    }
                }
            }
            if (owned && M12_AssetStatus_GameAvailable(status, games[g])) {
                m12_copy_string(status->runtimeDataDirs[index],
                                sizeof(status->runtimeDataDirs[index]), requestedDataDir);
                return 1;
            }
        }
    }
#else
    (void)options;
#endif
    memset(status, 0, sizeof(*status));
    status->dm1DungeonLanguage = m12_dm1_scan_language(options);
    FirestaffTheronMedia_Init(&status->theronMedia);
    if (FSP_ParentDir(parent, sizeof(parent), requestedDataDir)) {
        m12_copy_string(status->dataDir, sizeof(status->dataDir), parent);
    } else {
        m12_copy_string(status->dataDir, sizeof(status->dataDir), ".");
    }
    if (FSP_ResolveDataDir(legacyData, sizeof(legacyData), NULL)) {
        m12_copy_string(status->legacyFallbackDir,
                        sizeof(status->legacyFallbackDir),
                        legacyData);
    }
    for (i = 0; i < M12_ASSET_GAME_COUNT; ++i) {
        m12_copy_string(status->runtimeDataDirs[i],
                        sizeof(status->runtimeDataDirs[i]),
                        status->dataDir);
    }
    m12_init_version_metadata(status);
    for (i = 0; i < M12_ASSET_GAME_COUNT; ++i) {
        m12_init_required_file_metadata(status, i);
    }
#ifndef FIRESTAFF_ASSET_STATUS_TESTING
    if (dm1RejectedCount) {
        int index = m12_game_index_from_id("dm1");
        memcpy(status->requiredFiles[index], dm1RejectedFiles,
               dm1RejectedCount * sizeof(*dm1RejectedFiles));
        status->requiredFileCounts[index] = dm1RejectedCount;
    }
#endif
    status->originalFileCandidateFound = 1;
    m12_refresh_nexus_bpk_trailer_metadata(status, NULL, 0U);
    m12_classify_theron_media_path(status, requestedDataDir);
    m12_refresh_v22_modern_asset_status(status);
    return 1;
}

/* m12_theron_tracked_path_is_stale -- decide whether a previously
 * verified Theron Track 02 path/MD5 pair still matches the bytes on
 * disk.  Returns:
 *   1  -- path is empty, MD5 is empty, file is missing, or re-hashed
 *         MD5 differs from matchedMd5 (stale; reuse gate must refuse
 *         and fall through to a full scan).
 *   0  -- path exists as a regular file and its current MD5 matches
 *         matchedMd5 (safe to reuse).
 *
 * The re-hash is what makes the reuse gate safe under repeated
 * launches: the cached MD5 was correct at scan time, but a user can
 * delete, move, or replace the file in between.  We deliberately do
 * not rely on mtime/size because the launcher has no provenance for
 * those signals and a same-byte attack would slip past them anyway.
 *
 * Source-lock: src/shared/asset_status_m12.c
 *   m12_reuse_verified_theron_refresh (this module).  Theron's
 *   verification contract lives in src/theron/theron_v1_track02.c
 *   (TQR_RAW_BIN_BANK_ANCHOR_COUNT etc.); the four known Track 02 MD5s
 *   are duplicated between src/shared/asset_status_m12.c
 *   ::g_theronVersions and src/theron/theron_v1_boot.c
 *   ::g_theron_known_md5s so the launcher and the boot profile agree.
 *
 * The re-hash path is gated by FIRESTAFF_ASSET_STATUS_TESTING so
 * production builds still pay only one MD5 per scan, but tests can
 * prove the rejection counter goes up.  In CI (where every Theron
 * asset status test runs with the testing flag) the cost is local
 * and deterministic. */
static int m12_theron_tracked_path_is_stale(const char* matchedPath,
                                            const char* matchedMd5) {
#ifdef FIRESTAFF_ASSET_STATUS_TESTING
    char freshMd5[M12_ASSET_MD5_CAPACITY];
#endif
    if (!matchedPath || matchedPath[0] == '\0') {
        return 1;
    }
    if (!matchedMd5 || matchedMd5[0] == '\0') {
        return 1;
    }
    if (!FSP_FileExists(matchedPath)) {
        return 1;
    }
#ifdef FIRESTAFF_ASSET_STATUS_TESTING
    if (!m12_file_md5_hex(matchedPath, freshMd5)) {
        return 1;
    }
    if (strcmp(freshMd5, matchedMd5) != 0) {
        return 1;
    }
#endif
    return 0;
}

static int m12_reuse_verified_theron_refresh(M12_AssetStatus* status,
                                             const char* requestedDataDir) {
    int theronIndex = m12_game_index_from_id("theron");
    const M12_AssetVersionStatus* version;
    size_t requiredIndex;
    if (!status || theronIndex < 0 ||
        !requestedDataDir || requestedDataDir[0] == '\0' ||
        status->dataDir[0] == '\0' ||
        strcmp(status->dataDir, requestedDataDir) != 0 ||
        !status->theronAvailable) {
        return 0;
    }
    version = m12_first_matched_version(status, theronIndex);
    if (!version || !version->matched ||
        version->matchedPath[0] == '\0' ||
        version->matchedMd5[0] == '\0' ||
        status->runtimeDataDirs[theronIndex][0] == '\0') {
        return 0;
    }
    /* Stale-path guard: refuse to trust a cached verified Track 02
     * entry whose file has been deleted, moved, or replaced since the
     * previous scan.  Without this check the launcher would happily
     * report Theron AVAILABLE with a phantom path that no longer
     * exists, and M11_GameView_Start would later fail on the empty
     * file at asset-load time.  A refusal bumps the rejection counter
     * and forces the caller into the full-scan path, which rediscovers
     * whatever is actually on disk.
     *
     * This is the deterministic-safe side of the reuse gate: a
     * previous M12_AssetStatus_Scan() may have correctly verified a
     * Track 02 path, but until the next launch we cannot prove the
     * bytes are still the same.  Re-hashing on every reuse keeps the
     * contract honest. */
    if (m12_theron_tracked_path_is_stale(version->matchedPath,
                                         version->matchedMd5)) {
#ifdef FIRESTAFF_ASSET_STATUS_TESTING
        g_m12ScanMetrics.staleTheronRefreshRejections++;
#endif
        return 0;
    }
    for (requiredIndex = 0U;
         requiredIndex < status->requiredFileCounts[theronIndex];
         ++requiredIndex) {
        const M12_AssetRequiredFileStatus* required =
            &status->requiredFiles[theronIndex][requiredIndex];
        if (required->roleId && strcmp(required->roleId, "track02") == 0) {
            if (!required->matched ||
                strcmp(required->matchedPath, version->matchedPath) != 0 ||
                strcmp(required->matchedHash, version->matchedMd5) != 0) {
                return 0;
            }
#ifdef FIRESTAFF_ASSET_STATUS_TESTING
            g_m12ScanMetrics.reusableTheronRefreshes++;
#endif
            m12_refresh_v22_modern_asset_status(status);
            return 1;
        }
    }
    return 0;
}

static int m12_scan_theron_child_dir(M12_AssetStatus* status,
                                     const char* requestedDataDir,
                                     const char* childName,
                                     const char* grandchildName) {
    char child[M12_ASSET_DATA_DIR_CAPACITY];
    char grandchild[M12_ASSET_DATA_DIR_CAPACITY];
    const char* candidate;
    if (!status || !requestedDataDir || requestedDataDir[0] == '\0' ||
        !childName || childName[0] == '\0') {
        return 0;
    }
    if (!FSP_JoinPath(child, sizeof(child), requestedDataDir, childName)) {
        return 0;
    }
    candidate = child;
    if (grandchildName && grandchildName[0] != '\0') {
        if (!FSP_JoinPath(grandchild, sizeof(grandchild), child, grandchildName)) {
            return 0;
        }
        candidate = grandchild;
    }
    if (!FSP_DirExists(candidate)) {
        return 0;
    }
    return m12_scan_direct_theron_request(status, candidate, requestedDataDir);
}

static int m12_scan_theron_direct_launch_roots(M12_AssetStatus* status,
                                               const char* requestedDataDir) {
    if (!status) {
        return 0;
    }
    if (m12_scan_direct_theron_request(status, requestedDataDir,
                                        requestedDataDir)) {
        return 1;
    }
    if (!requestedDataDir || requestedDataDir[0] == '\0' ||
        !FSP_DirExists(requestedDataDir)) {
        return 0;
    }
    /* Prefer raw Track 02 captures when the user points at the broad
     * data root: the Rev1 ISO files under theron/ are valid hash
     * markers, but the raw BINs in theron-extras/ currently carry the
     * useful startup bank anchors consumed by src/theron/theron_v1_track02.c. */
    if (m12_scan_theron_child_dir(status, requestedDataDir, "theron-extras", "japan")) {
        return 1;
    }
    if (m12_scan_theron_child_dir(status, requestedDataDir, "theron-extras", "usa")) {
        return 1;
    }
    if (m12_scan_theron_child_dir(status, requestedDataDir, "theron", NULL)) {
        return 1;
    }
    if (m12_scan_theron_child_dir(status, requestedDataDir, "theron", "jp")) {
        return 1;
    }
    if (m12_scan_theron_child_dir(status, requestedDataDir, "theron", "us")) {
        return 1;
    }
    if (m12_scan_theron_arbitrary_direct_launch_root(status, requestedDataDir)) {
        return 1;
    }
    return 0;
}

/* The public entry points below wrap the scan body in a single asset scan
 * cache batch.  Without the batch, every internal asset_find_by_md5*() call
 * opens the on-disk cache, does one lookup, then closes and rewrites it -
 * across a full data-directory scan that is thousands of open/save cycles.
 * With the batch open for the whole scan, unchanged files hit the in-memory
 * cache immediately and disk I/O is bounded to one load and one save per
 * scan. */
static int M12_AssetStatus_ScanWithOptionsImpl(
    M12_AssetStatus* status,
    const char* requestedDataDir,
    const M12_AssetStatusScanOptions* options);

void M12_AssetStatus_Scan(M12_AssetStatus* status, const char* requestedDataDir) {
    asset_scan_cache_batch_begin();
    (void)M12_AssetStatus_ScanWithOptionsImpl(status, requestedDataDir, NULL);
    asset_scan_cache_batch_end();
}

int M12_AssetStatus_ScanWithOptions(M12_AssetStatus* status,
                                    const char* requestedDataDir,
                                    const M12_AssetStatusScanOptions* options) {
    int result;
    asset_scan_cache_batch_begin();
    result = M12_AssetStatus_ScanWithOptionsImpl(status, requestedDataDir,
                                                 options);
    asset_scan_cache_batch_end();
    return result;
}

static int M12_AssetStatus_ScanWithOptionsImpl(
    M12_AssetStatus* status,
    const char* requestedDataDir,
    const M12_AssetStatusScanOptions* options) {
    char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY];
    char legacyFallbackSnapshot[M12_ASSET_DATA_DIR_CAPACITY];
    char containerParent[M12_ASSET_DATA_DIR_CAPACITY];
    char promotedDataRoot[M12_ASSET_DATA_DIR_CAPACITY];
    const char* effectiveRequestedDataDir = requestedDataDir;
    M12_ScanProgressContext progressCtx;
    size_t rootCount;
    int dataDirResolvedToMatchedRoot = 0;
    int requestedFileScanParent = 0;
    int honorRequestedDataDir = options && options->honorRequestedDataDir;
    int i;
    if (!status) {
        return 0;
    }
    status->dm1DungeonLanguage = m12_dm1_scan_language(options);
    /* Fresh full scan: drop missing-extractor diagnostics from any previous
     * pass so the launcher only reports archives skipped by this scan. */
    asset_scan_clear_missing_extractor_diagnostics();
    asset_scan_clear_access_denied_directories();
    progressCtx.status = status;
    progressCtx.options = options;
    m12_scan_progress_init(&status->scanProgress);
    if (!m12_scan_progress_update(&progressCtx,
                                  "checking cached resume paths",
                                  NULL,
                                  requestedDataDir,
                                  0)) {
        m12_scan_publish_cancelled_status(status, requestedDataDir, NULL);
        return 0;
    }
    if (!(options && options->scanAllGames) &&
        m12_reuse_verified_theron_refresh(status, requestedDataDir)) {
        m12_scan_progress_finish(status, 1, 0);
        return 1;
    }
    if (!m12_scan_progress_update(&progressCtx,
                                  "checking direct launch path",
                                  "theron",
                                  requestedDataDir,
                                  0)) {
        m12_scan_publish_cancelled_status(status, requestedDataDir, NULL);
        return 0;
    }
    if (!(options && options->scanAllGames) &&
        m12_scan_direct_theron_request(status, requestedDataDir,
                                        requestedDataDir)) {
        m12_scan_progress_finish(status, 1, 0);
        return 1;
    }
    if (!m12_scan_progress_update(&progressCtx,
                                  "checking direct launch path",
                                  "nexus",
                                  requestedDataDir,
                                  0)) {
        m12_scan_publish_cancelled_status(status, requestedDataDir, NULL);
        return 0;
    }
    if (!(options && options->scanAllGames) &&
        m12_scan_direct_nexus_request(status, requestedDataDir, NULL)) {
        m12_scan_progress_finish(status, 1, 0);
        return 1;
    }
    if (!(options && options->scanAllGames) &&
        m12_nexus_cue_has_game_tree(requestedDataDir)) {
        /* A structurally recognized but region-unverified Nexus CUE must not
         * fall through to a sibling full image or unrelated extracted tree. */
        m12_publish_rejected_direct_nexus_cue(status, requestedDataDir);
        return 1;
    }
#ifndef FIRESTAFF_ASSET_STATUS_TESTING
    if (requestedDataDir &&
        (m12_ascii_equals_ignore_case(strrchr(requestedDataDir, '.'), ".zip") ||
         m12_dm1_explicit_disk(requestedDataDir)) &&
        m12_scan_explicit_file_request(status, requestedDataDir, options)) {
        if (status->scanProgress.cancelled || status->scanProgress.cancelRequested ||
            (options && options->cancelFlag && *options->cancelFlag)) {
            m12_scan_publish_cancelled_status(status, requestedDataDir, NULL);
            return 0;
        }
        m12_scan_progress_finish(status, 1, 0);
        return 1;
    }
#endif
    if (FSP_FileExists(requestedDataDir) &&
        !FSP_DirExists(requestedDataDir) &&
        m12_explicit_path_is_archive(requestedDataDir)) {
        /* An explicit container is still a file selection, not a runtime
         * directory. Scan its containing directory while retaining the
         * selected path for the hash-first admission helpers. This keeps
         * dataDir/runtime discovery stable for rejected ISO/BIN/ZIP paths
         * and prevents a file path from leaking as a directory root. */
        if (FSP_ParentDir(containerParent, sizeof(containerParent),
                          requestedDataDir)) {
            effectiveRequestedDataDir = containerParent;
        } else {
            effectiveRequestedDataDir = requestedDataDir;
        }
        requestedFileScanParent = 1;
    } else if (FSP_FileExists(requestedDataDir) &&
               !FSP_DirExists(requestedDataDir) &&
               FSP_ParentDir(containerParent, sizeof(containerParent), requestedDataDir)) {
        /* Hash-first explicit file handling. A direct path may be a
         * ZIP/ISO/BIN container, a correctly hashed Track/image file with an
         * arbitrary extension, or a renamed GRAPHICS/DUNGEON payload. Do not
         * publish the legacy generic "file candidate" status before the
         * recursive hash scanner has had a chance to inspect its parent.
         * Archive-backed DM2 stays virtual and launch-blocked here; it is
         * never materialized by the generic cache path. */
        effectiveRequestedDataDir = containerParent;
        requestedFileScanParent = 1;
    } else if (!honorRequestedDataDir &&
               m12_promote_game_subdir_scan_root(requestedDataDir,
                                                 promotedDataRoot)) {
        /* A generic cross-game scan may receive a known game leaf under an
         * existing parent.  Promote that request to the parent so its
         * availability matches an unscoped CLI scan.  A menu scan that must
         * preserve a user-selected root sets honorRequestedDataDir.  Do not
         * require recognizable filenames: discovery is hash-first, and media
         * files may be renamed archives/images/payloads. */
        effectiveRequestedDataDir = promotedDataRoot;
    }
    if (!m12_scan_progress_update(&progressCtx,
                                  "checking explicit file request",
                                  NULL,
                                  requestedDataDir,
                                  0)) {
        m12_scan_publish_cancelled_status(status, requestedDataDir, NULL);
        return 0;
    }
    if (!requestedFileScanParent &&
        m12_scan_explicit_file_request(status, requestedDataDir, options)) {
        m12_scan_progress_finish(status, 1, 0);
        return 1;
    }
    memset(status, 0, sizeof(*status));
    status->dm1DungeonLanguage = m12_dm1_scan_language(options);
    m12_scan_progress_init(&status->scanProgress);
    progressCtx.status = status;
    FirestaffTheronMedia_Init(&status->theronMedia);
    /* The FM Towns CSB admission path runs before the generic per-game hash
     * pass, because it must unwrap its raw CD image first.  Give that path
     * the same catalog metadata as the generic pass: it records a verified
     * language variant before m12_fill_game_versions refreshes all entries.
     * Without this initialization, its versionId comparison dereferences a
     * NULL slot when a retail FM Towns ZIP is the only CSB candidate. */
    m12_init_version_metadata(status);
    rootCount = m12_build_search_roots(roots, effectiveRequestedDataDir, status->legacyFallbackDir);
    m12_copy_string(legacyFallbackSnapshot, sizeof(legacyFallbackSnapshot),
                    status->legacyFallbackDir);
    if (!m12_scan_progress_update(&progressCtx,
                                  "building search roots",
                                  NULL,
                                  rootCount > 0U ? roots[0] : effectiveRequestedDataDir,
                                  1)) {
        m12_scan_publish_cancelled_status(status, effectiveRequestedDataDir,
                                          legacyFallbackSnapshot);
        return 0;
    }
    if (effectiveRequestedDataDir && effectiveRequestedDataDir[0] != '\0') {
        m12_copy_string(status->dataDir,
                        sizeof(status->dataDir),
                        effectiveRequestedDataDir);
    } else if (rootCount > 0U) {
        m12_copy_string(status->dataDir, sizeof(status->dataDir), roots[0]);
    }
    for (i = 0; i < M12_ASSET_GAME_COUNT; ++i) {
        m12_copy_string(status->runtimeDataDirs[i],
                        sizeof(status->runtimeDataDirs[i]),
                        status->dataDir);
    }
    if (!m12_scan_progress_update(&progressCtx,
                                  "checking original file candidates",
                                  NULL,
                                  status->dataDir,
                                  1)) {
        m12_scan_publish_cancelled_status(status, requestedDataDir,
                                          legacyFallbackSnapshot);
        return 0;
    }
    if (!m12_scan_original_candidates(status, roots, rootCount, &progressCtx)) {
        m12_scan_publish_cancelled_status(status, requestedDataDir,
                                          legacyFallbackSnapshot);
        return 0;
    }
    int userExplicitDataDir = (requestedDataDir && requestedDataDir[0] != '\0') ? 1 : 0;
    for (i = 0; i < M12_ASSET_GAME_COUNT; ++i) {
        int csbFmtownsAdmitted = 0;
        if (!m12_scan_progress_update(&progressCtx,
                                      "matching game versions",
                                      g_games[i].gameId,
                                      status->dataDir,
                                      1)) {
            m12_scan_publish_cancelled_status(status, requestedDataDir,
                                              legacyFallbackSnapshot);
            return 0;
        }
        if (strcmp(g_games[i].gameId, "csb") == 0) {
            csbFmtownsAdmitted = m12_admit_csb_fmtowns_loose_tree(
                status, i, roots, rootCount);
            /* A broad root may contain both an extracted CDATA tree and its
             * authenticated retail CD image. Prefer the complete image: its
             * CUE and audio tracks are required by the native F0719 route.
             * ReDMCSB TOWNSIO.C F0719 and ANIM.C F2275. */
            csbFmtownsAdmitted = m12_admit_csb_fmtowns_archive(status, i,
                roots, rootCount, &progressCtx) || csbFmtownsAdmitted;
            if (status->scanProgress.cancelRequested ||
                status->scanProgress.cancelled) {
                m12_scan_publish_cancelled_status(status, requestedDataDir,
                                                  legacyFallbackSnapshot);
                return 0;
            }
        }
        m12_fill_game_versions(status,
                               i,
                               roots,
                               rootCount,
                               &dataDirResolvedToMatchedRoot,
                               userExplicitDataDir,
                               csbFmtownsAdmitted);
        if (strcmp(g_games[i].gameId, "csb") == 0) {
            (void)m12_admit_csb_atari_directory_zips(
                status, i, roots, rootCount, &progressCtx);
            if (status->scanProgress.cancelRequested ||
                status->scanProgress.cancelled) {
                m12_scan_publish_cancelled_status(status, requestedDataDir,
                                                  legacyFallbackSnapshot);
                return 0;
            }
        }
        if (strcmp(g_games[i].gameId, "dm1") == 0) {
            (void)m12_admit_dm1_fmtowns_archive(
                status, i, roots, rootCount, requestedDataDir);
            (void)m12_admit_dm1_amiga_archive_packages(
                status, i, roots, rootCount, requestedDataDir);
            (void)m12_admit_explicit_dm1_atari_image(status, i,
                                                      requestedDataDir);
            (void)m12_admit_dm1_atari_st_nested_archive(
                status, i, roots, rootCount, requestedDataDir);
        }
        if (strcmp(g_games[i].gameId, "csb") == 0) {
            m12_admit_csb_amiga31_english_program_package(
                status, i, roots, rootCount, requestedDataDir);
            m12_admit_csb_amiga31_title_package(status, i, roots, rootCount);
            m12_require_csb_amiga31_package_identity(status, i);
        }
        if (strcmp(g_games[i].gameId, "dm2") == 0) {
#ifndef FIRESTAFF_ASSET_STATUS_TESTING
            if ((!requestedDataDir || !FSP_FileExists(requestedDataDir) ||
                 FSP_DirExists(requestedDataDir)) &&
                !m12_admit_dm2_directory_zips(status, i, roots, rootCount,
                                               &progressCtx)) {
                m12_scan_publish_cancelled_status(status, requestedDataDir, NULL);
                return 0;
            }
#endif
            (void)m12_admit_dm2_fmtowns_archive(status, i, roots, rootCount,
                                                requestedDataDir);
#ifndef FIRESTAFF_ASSET_STATUS_TESTING
            (void)m12_admit_dm2_amiga_archive(status, i, roots, rootCount,
                                              requestedDataDir);
            (void)m12_admit_dm2_mac_archive(status, i, roots, rootCount,
                                             requestedDataDir);
#endif
        } else if (strcmp(g_games[i].gameId, "csb") == 0) {
            /* m12_fill_game_versions retains the verified FM Towns rows.
             * Do not reopen the same disc image solely to restore them. */
        }
        /* Finish this game's launch receipt before moving to the next one.
         * The order above is DM1, CSB, DM2, Nexus, Theron, so the launcher
         * can publish authenticated early-game results without waiting for
         * the later games' archive admission. */
        const M12_AssetVersionStatus* selected =
            m12_first_matched_version(status, i);
        int skipNestedArchiveScan = strcmp(g_games[i].gameId, "csb") == 0 &&
            selected && selected->versionId &&
            (strcmp(selected->versionId, "fmtowns-en") == 0 ||
             strcmp(selected->versionId, "fmtowns-ja") == 0);
        m12_select_dm1_archive_owner(status, i, requestedDataDir);
        m12_select_dm1_loose_file(status, i, requestedDataDir);
        m12_select_dm2_loose_file(status, i, requestedDataDir);
        m12_select_csb_english_loose_file(status, i, requestedDataDir);
        int reqMatch = m12_fill_required_files(status, i, roots, rootCount,
                                               skipNestedArchiveScan);
        int nexusArchiveAdmitted = strcmp(g_games[i].gameId, "nexus") == 0 &&
            m12_admit_nexus_7z_directory_source(status, i, roots, rootCount);
        int nexusCueAdmitted = strcmp(g_games[i].gameId, "nexus") == 0 &&
            m12_admit_nexus_cue_directory_sources(status, i, roots, rootCount);
        if (nexusArchiveAdmitted) {
            size_t requiredIndex;
            reqMatch = 1;
            for (requiredIndex = 0U;
                 requiredIndex < status->requiredFileCounts[i];
                 ++requiredIndex) {
                M12_AssetRequiredFileStatus *required =
                    &status->requiredFiles[i][requiredIndex];
                if (required->roleId && strcmp(required->roleId, "data") == 0) {
                    required->matched = 1;
                    m12_copy_string(required->matchedPath,
                                    sizeof(required->matchedPath),
                                    status->versions[i][m12_nexus_version_index_for_md5(
                                        "cf158b32f342c168fc570d36a0f1c637")].matchedPath);
                    m12_copy_string(required->sourcePath,
                                    sizeof(required->sourcePath),
                                    required->matchedPath);
                    m12_copy_string(required->matchedHash,
                                    sizeof(required->matchedHash),
                                    "cf158b32f342c168fc570d36a0f1c637");
                }
            }
        }
        if (nexusCueAdmitted) reqMatch = 1;
        if (strcmp(g_games[i].gameId, "dm1") == 0) {
            size_t requiredIndex;
            m12_publish_dm1_required_owner(status, i, 0);
            /* The Atari preservation set is ZIP -> ZIP -> STX.  The generic
             * required-file pass cannot enumerate the STX filesystem and
             * resets its role rows, so restore the same already hash-verified
             * virtual GRAPHICS.DAT/DUNGEON.DAT receipts here.  Do not unpack
             * the selected original medium or borrow a sibling edition. */
            (void)m12_admit_dm1_atari_st_nested_archive(
                status, i, roots, rootCount, requestedDataDir);
            /* The same generic pass also cannot enumerate the supplied
             * Amiga ZIP -> ZIP -> ADF package.  Re-publish its two
             * hash-verified original members before calculating the shared
             * required-file gate; do not let the Atari recovery erase a
             * selected Amiga source owner. */
            (void)m12_admit_dm1_amiga_archive_packages(
                status, i, roots, rootCount, requestedDataDir);
            reqMatch = status->requiredFileCounts[i] > 0U;
            for (requiredIndex = 0U;
                 requiredIndex < status->requiredFileCounts[i];
                 ++requiredIndex) {
                if (status->requiredFiles[i][requiredIndex].required &&
                    !status->requiredFiles[i][requiredIndex].matched) {
                    reqMatch = 0;
                    break;
                }
            }
        }
        if (strcmp(g_games[i].gameId, "dm2") == 0) {
            size_t requiredIndex;
            m12_publish_dm2_pc_dos_required_files(status, i);
            m12_publish_dm2_fmtowns_required_files(status, i);
            m12_publish_dm2_mac_required_files(status, i);
#ifndef FIRESTAFF_ASSET_STATUS_TESTING
            m12_publish_dm2_amiga_required_files(status, i);
#endif
            reqMatch = status->requiredFileCounts[i] > 0U;
            for (requiredIndex = 0U;
                 requiredIndex < status->requiredFileCounts[i];
                 ++requiredIndex) {
                if (status->requiredFiles[i][requiredIndex].required &&
                    !status->requiredFiles[i][requiredIndex].matched) {
                    reqMatch = 0;
                    break;
                }
            }
        } else if (strcmp(g_games[i].gameId, "csb") == 0) {
            size_t requiredIndex;
            m12_publish_csb_fmtowns_required_files(status, i, 0);
            m12_publish_csb_atari_required_files(status, i);
            reqMatch = status->requiredFileCounts[i] > 0U;
            for (requiredIndex = 0U;
                 requiredIndex < status->requiredFileCounts[i];
                 ++requiredIndex) {
                if (status->requiredFiles[i][requiredIndex].required &&
                    !status->requiredFiles[i][requiredIndex].matched) {
                    reqMatch = 0;
                    break;
                }
            }
        }
        m12_prefer_dm2_loose_graphics_runtime_dir(status, i);
        if (!m12_scan_progress_update(&progressCtx,
                                      "matching required files",
                                      g_games[i].gameId,
                                      status->dataDir,
                                      1)) {
            m12_scan_publish_cancelled_status(status, requestedDataDir,
                                              legacyFallbackSnapshot);
            return 0;
        }
        m12_apply_required_game_availability(status, i, reqMatch);
        if (!status->originalFileCandidateFound) {
            size_t fileIndex;
            for (fileIndex = 0U; fileIndex < status->requiredFileCounts[i]; ++fileIndex) {
                if (status->requiredFiles[i][fileIndex].matched) {
                    status->originalFileCandidateFound = 1;
                    break;
                }
            }
        }
        if (!m12_scan_progress_update(&progressCtx,
                                      "preparing runtime media",
                                      g_games[i].gameId,
                                      status->runtimeDataDirs[i],
                                      1)) {
            m12_scan_publish_cancelled_status(status, requestedDataDir,
                                              legacyFallbackSnapshot);
            return 0;
        }
        if (!m12_prepare_runtime_media_owner(status, i)) {
            m12_apply_required_game_availability(status, i, 0);
        }
        m12_prefer_dm2_loose_graphics_runtime_dir(status, i);
        m12_normalize_dm2_runtime_owner(status, i);
        m12_preserve_dm1_game_data_root(status, i);
        m12_report_dm1_selected_files(status, i, requestedDataDir);
        m12_admit_dm1_iigs(status, i, roots, rootCount, requestedDataDir, options);
        if (strcmp(g_games[i].gameId, "nexus") == 0) {
            /* Nexus can publish as soon as its own admission is complete.
             * Its optional BPK trailer receipt is independent of Theron's
             * later CUE/Track 02 refresh, so do not hold the Nexus menu card
             * until that final game finishes scanning. */
            m12_refresh_nexus_bpk_trailer_metadata(status, roots, rootCount);
        }
    }
    if (!m12_scan_progress_update(&progressCtx,
                                  "refreshing media metadata",
                                  NULL,
                                  status->dataDir,
                                  1)) {
        m12_scan_publish_cancelled_status(status, requestedDataDir,
                                          legacyFallbackSnapshot);
        return 0;
    }
    m12_scan_theron_original_zip_packages(status, roots, rootCount);
    m12_scan_theron_cue_packages(status, roots, rootCount);
    m12_refresh_theron_media_status(status, roots, rootCount);
    m12_refresh_theron_track02_loader_receipt(status);

    m12_refresh_v22_modern_asset_status(status);
    /* Launcher diagnostic: external archives that were skipped because no
     * supported extractor (7zz/7z/bsdtar) is installed. Surfaced on the
     * launcher log and via --scan-data; install one of the listed tools
     * and rescan to unlock hash matching inside those archives. */
    {
        int missingExtractors = asset_scan_missing_extractor_count();
        if (missingExtractors > 0) {
            int diagIndex;
            for (diagIndex = 0; diagIndex < missingExtractors; ++diagIndex) {
                const char* archivePath =
                    asset_scan_missing_extractor_path(diagIndex);
                if (asset_external_archive_tool_available(archivePath)) {
                    fprintf(stderr,
                            "asset scan: external archive skipped (restart with --enable-external-archive-tools to scan): %s\n",
                            archivePath);
                } else {
                    fprintf(stderr,
                            "asset scan: external archive skipped (install one of %s): %s\n",
                            asset_scan_missing_extractor_tools(diagIndex),
                            archivePath);
                }
            }
        }
    }
    {
        const char* diagnosticRoots[M12_SEARCH_ROOT_COUNT];
        size_t diagnosticRootIndex;
        for (diagnosticRootIndex = 0U;
             diagnosticRootIndex < rootCount;
             ++diagnosticRootIndex) {
            diagnosticRoots[diagnosticRootIndex] =
                roots[diagnosticRootIndex];
        }
        asset_scan_filter_access_denied_directories(diagnosticRoots,
                                                     rootCount);
    }
    {
        int deniedDirectories = asset_scan_access_denied_directory_count();
        int diagIndex;
        for (diagIndex = 0; diagIndex < deniedDirectories; ++diagIndex) {
            const char* directory =
                asset_scan_access_denied_directory_path(diagIndex);
            fprintf(stderr,
                    "asset scan: directory could not be read (check folder access permissions and rescan): %s\n",
                    directory ? directory : "(unknown path)");
        }
    }
    m12_scan_progress_finish(status, 1, 0);
    return 1;
}

void M12_AssetStatus_ScanGame(M12_AssetStatus* status,
                              const char* requestedDataDir,
                              const char* gameId) {
    M12_AssetStatus_ScanGameWithOptions(status, requestedDataDir, gameId, NULL);
}

static void m12_build_default_theron_capture_plan(
    const Theron_V1Track02CampaignMediaDiscoveryReceipt* media,
    Theron_V1Track02CaptureTargetPlan* out) {
    size_t i;
    if (!out || !media) return;
    memset(out, 0, sizeof(*out));
    out->valid = 1;
    for (i = 0u; i < THERON_V1_TRACK02_CAPTURE_TARGET_COUNT; ++i) {
        out->targets[i].route = (Theron_V1Track02CaptureTargetRoute)i;
        out->targets[i].track02_variant = media->track02_variant;
        snprintf(out->targets[i].track02_md5,
                 sizeof(out->targets[i].track02_md5),
                 "%s",
                 media->track02_md5);
    }
}

int M12_AssetStatus_ScanTheronCampaignMedia(
    M12_AssetStatus* status,
    const char* requestedMediaPath,
    const char* expectedTrack02Md5,
    const Theron_V1Track02CaptureTargetPlan* plan) {
    Theron_V1Track02CampaignMediaDiscoveryReceipt media;
    Theron_V1Track02CaptureTargetPlan defaultPlan;
    const Theron_V1Track02CaptureTargetPlan* effectivePlan = plan;
    int launchReady = 0;
    if (!status) return 0;
    memset(&media, 0, sizeof(media));
    memset(&defaultPlan, 0, sizeof(defaultPlan));
    if (!theron_v1_track02_campaign_media_discover(requestedMediaPath,
                                                     expectedTrack02Md5, 4,
                                                     &media)) {
        m12_publish_theron_campaign_media(status, requestedMediaPath, &media, plan, 0);
        return 0;
    }
    if (!effectivePlan) {
        m12_build_default_theron_capture_plan(&media, &defaultPlan);
        effectivePlan = &defaultPlan;
    }
    launchReady = media.status == THERON_V1_TRACK02_CAMPAIGN_MEDIA_READY &&
        !media.ambiguous &&
        media.launchable_direct_media && media.exact_layout_bound &&
        theron_v1_track02_campaign_media_bind_capture_plan(&media, effectivePlan);
    m12_publish_theron_campaign_media(status, requestedMediaPath, &media, effectivePlan, launchReady);
    return launchReady;
}

void M12_AssetStatus_ScanGameWithOptions(
    M12_AssetStatus* status,
    const char* requestedDataDir,
    const char* gameId,
    const M12_AssetStatusScanOptions* options) {
    char roots[M12_SEARCH_ROOT_COUNT][M12_ASSET_DATA_DIR_CAPACITY];
    char containerParent[M12_ASSET_DATA_DIR_CAPACITY];
    const char* effectiveRequestedDataDir = requestedDataDir;
    size_t rootCount;
    int gameIndex;
    int dataDirResolvedToMatchedRoot = 0;
    int csbFmtownsAdmitted = 0;
    int dm1FmtownsAdmitted = 0;
    int unsupportedPc9821Explicit = gameId && strcmp(gameId, "dm2") == 0 &&
        requestedDataDir && requestedDataDir[0] &&
        strstr(requestedDataDir,
               "Dungeon-Master-II-Skullkeep_PC-9821_JA.zip") != NULL &&
        FSP_FileExists(requestedDataDir) && !FSP_DirExists(requestedDataDir);
    int nexusArchiveAdmitted = 0;
    int nexusCueAdmitted = 0;
    int reqMatch;
    M12_ScanProgressContext progressCtx;
    int i;
    if (!status) {
        return;
    }
    gameIndex = m12_game_index_from_id(gameId);
    if (gameIndex < 0) {
        (void)M12_AssetStatus_ScanWithOptions(status, requestedDataDir, options);
        return;
    }
    status->dm1DungeonLanguage = m12_dm1_scan_language(options);
    if (!(options && options->scanAllGames) &&
        gameId && strcmp(gameId, "theron") == 0) {
        if (m12_reuse_verified_theron_refresh(status, requestedDataDir)) {
            return;
        }
        if (m12_scan_theron_direct_launch_roots(status, requestedDataDir)) {
            return;
        }
    }
    if (!(options && options->scanAllGames) &&
        gameId && strcmp(gameId, "nexus") == 0) {
        char nexusLeaf[M12_ASSET_DATA_DIR_CAPACITY];
        const char* nexusRequestedDir = requestedDataDir;
        /* The documented multi-game data root keeps each game below its ID.
         * Scope only the explicit Nexus launch request to that leaf; the
         * ordinary launcher inventory must remain a cross-game scan. */
        if (requestedDataDir && requestedDataDir[0] != '\0' &&
            FSP_JoinPath(nexusLeaf, sizeof(nexusLeaf), requestedDataDir,
                         "nexus") && FSP_DirExists(nexusLeaf)) {
            nexusRequestedDir = nexusLeaf;
        }
        if (m12_scan_direct_nexus_request(status, nexusRequestedDir,
                                          requestedDataDir)) {
            return;
        }
        if (FSP_FileExists(nexusRequestedDir) &&
            m12_nexus_path_has_cue_extension(nexusRequestedDir)) {
            /* An explicitly selected CUE is terminal media selection. If its
             * own data track does not authenticate as Nexus, do not scan its
             * parent and silently launch a sibling disc or extracted tree. */
            m12_publish_rejected_direct_nexus_cue(status, nexusRequestedDir);
            return;
        }
    }
    if (FSP_FileExists(requestedDataDir) &&
        !FSP_DirExists(requestedDataDir) &&
        ((!m12_explicit_path_is_archive(requestedDataDir) &&
          !(gameId && strcmp(gameId, "dm1") == 0 && m12_dm1_explicit_disk(requestedDataDir))) ||
         /* The DM1 Amiga v2.0 preservation package is ZIP -> ZIP -> ADF.
          * Its native admission is a named, hash-verified bounded reader;
          * give that reader the package's containing search root while the
          * explicit archive remains its selected runtime provenance. */
         (gameId && strcmp(gameId, "dm1") == 0 &&
          strstr(requestedDataDir,
                 "Dungeon-Master_Amiga_EN_Version-20.zip") != NULL)) &&
        FSP_ParentDir(containerParent, sizeof(containerParent), requestedDataDir)) {
        effectiveRequestedDataDir = containerParent;
    }

    memset(status, 0, sizeof(*status));
    status->dm1DungeonLanguage = m12_dm1_scan_language(options);
    FirestaffTheronMedia_Init(&status->theronMedia);
    m12_scan_progress_init(&status->scanProgress);
    progressCtx.status = status;
    progressCtx.options = options;
    rootCount = m12_build_search_roots(roots,
                                       effectiveRequestedDataDir,
                                       status->legacyFallbackDir);
    if (rootCount == 1U &&
        effectiveRequestedDataDir && effectiveRequestedDataDir[0] != '\0' &&
        (strcmp(gameId, "dm1") == 0 || strcmp(gameId, "csb") == 0 ||
         strcmp(gameId, "dm2") == 0)) {
        char gameLeaf[M12_ASSET_DATA_DIR_CAPACITY];
        /* An unqualified CLI launch needs only the selected game's editions.
         * Keep status->dataDir on the persisted collection root so reopening
         * the start menu still exposes every game. The matched runtime path
         * continues to resolve from the selected game's authentic media. */
        if (FSP_JoinPath(gameLeaf, sizeof(gameLeaf), roots[0], gameId) &&
            FSP_DirExists(gameLeaf)) {
            m12_copy_string(roots[0], sizeof(roots[0]), gameLeaf);
        }
    }
    if (effectiveRequestedDataDir && effectiveRequestedDataDir[0] != '\0') {
        m12_copy_string(status->dataDir,
                        sizeof(status->dataDir),
                        effectiveRequestedDataDir);
    } else if (rootCount > 0U) {
        m12_copy_string(status->dataDir, sizeof(status->dataDir), roots[0]);
    }
    for (i = 0; i < M12_ASSET_GAME_COUNT; ++i) {
        m12_copy_string(status->runtimeDataDirs[i],
                        sizeof(status->runtimeDataDirs[i]),
                        status->dataDir);
    }
    m12_init_version_metadata(status);
    for (i = 0; i < M12_ASSET_GAME_COUNT; ++i) {
        m12_init_required_file_metadata(status, i);
    }
    if (options && options->progressFn) {
        size_t rootIndex;
        for (rootIndex = 0; rootIndex < rootCount; ++rootIndex) {
            if (!m12_scan_progress_update(&progressCtx, "search root",
                                          gameId, roots[rootIndex], 0)) return;
        }
    }
    if (unsupportedPc9821Explicit) {
        /* An explicit unsupported archive is not a request to fall back to
         * another DM2 edition found beside it.  Keep catalog metadata for the
         * normal unavailable-game message, but do not scan its parent. */
        m12_copy_string(status->dataDir, sizeof(status->dataDir),
                        requestedDataDir);
        for (i = 0; i < M12_ASSET_GAME_COUNT; ++i) {
            m12_copy_string(status->runtimeDataDirs[i],
                            sizeof(status->runtimeDataDirs[i]),
                            requestedDataDir);
        }
        m12_scan_progress_finish(status, 1, 0);
        return;
    }

    /* Direct game launch must not scan all known games.  The visible start
     * menu uses M12_AssetStatus_Scan() for cross-game availability; this
     * path is only for `--game`/selected launch and resolves the selected
     * game's source hashes and required runtime files. */
    {
        if (options && options->progressFn &&
            !m12_scan_progress_update(&progressCtx, "matching editions",
                                      gameId, requestedDataDir, 0)) return;
        if (strcmp(g_games[gameIndex].gameId, "csb") == 0) {
            csbFmtownsAdmitted = m12_admit_csb_fmtowns_loose_tree(
                status, gameIndex, roots, rootCount);
            csbFmtownsAdmitted = m12_admit_csb_fmtowns_archive(
                status, gameIndex, roots, rootCount, &progressCtx) ||
                csbFmtownsAdmitted;
            if (status->scanProgress.cancelRequested ||
                status->scanProgress.cancelled) return;
        }
        m12_fill_game_versions(status,
                                   gameIndex,
                                   roots,
                                   rootCount,
                                   &dataDirResolvedToMatchedRoot,
                                   (requestedDataDir && requestedDataDir[0] != '\0'),
                                   (options && options->looseFilesOnly) ||
                                   csbFmtownsAdmitted);
        if (strcmp(g_games[gameIndex].gameId, "csb") == 0) {
            (void)m12_admit_explicit_csb_atari_image(status, gameIndex,
                                                      requestedDataDir);
        }
        if (strcmp(g_games[gameIndex].gameId, "nexus") == 0) {
            nexusArchiveAdmitted = m12_admit_nexus_7z_directory_source(
                status, gameIndex, roots, rootCount);
        }
        if (strcmp(g_games[gameIndex].gameId, "dm1") == 0) {
            dm1FmtownsAdmitted = m12_admit_dm1_fmtowns_archive(
                status, gameIndex, roots, rootCount, requestedDataDir);
            (void)m12_admit_dm1_amiga_archive_packages(
                status, gameIndex, roots, rootCount, requestedDataDir);
            (void)m12_admit_explicit_dm1_atari_image(status, gameIndex,
                                                      requestedDataDir);
            (void)m12_admit_dm1_atari_st_nested_archive(
                status, gameIndex, roots, rootCount, requestedDataDir);
        }
        if (strcmp(g_games[gameIndex].gameId, "csb") == 0) {
            m12_admit_csb_amiga31_english_program_package(
                status, gameIndex, roots, rootCount, requestedDataDir);
            m12_admit_csb_amiga31_title_package(status, gameIndex, roots,
                                                 rootCount);
            /* Keep direct --game scans on the same package-selection path
             * as the full launcher scan.  A broad CSB root can contain the
             * A31 title package before the FM Towns CD.  Without this
             * separation pass, the generic Amiga GRAPHICS.DAT row remains
             * the first match, so the already-admitted F31E/F31J pair never
             * becomes the selected launch receipt.  That made
             * --game csb --fm-towns report the game as unavailable even
             * though --scan-data had verified both FM Towns editions.
             * ReDMCSB COMPILE.H 199-243 keeps these media families apart. */
            m12_require_csb_amiga31_package_identity(status, gameIndex);
        }
        /* m12_fill_game_versions retains the verified nested-CD rows, so a
         * direct CSB scan does not reopen the selected multi-hundred-megabyte
         * archive only to restore them. */
    if (strcmp(g_games[gameIndex].gameId, "dm2") == 0) {
#ifndef FIRESTAFF_ASSET_STATUS_TESTING
            if (requestedDataDir && FSP_FileExists(requestedDataDir) &&
                m12_ascii_equals_ignore_case(strrchr(requestedDataDir, '.'), ".zip")) {
                if (m12_admit_dm2_zip_profile(status, gameIndex,
                        requestedDataDir, 1, &progressCtx) < 0) {
                    m12_scan_publish_cancelled_status(status, requestedDataDir,
                                                      gameId);
                    return;
                }
            } else
#endif
            {
#ifndef FIRESTAFF_ASSET_STATUS_TESTING
                if ((!requestedDataDir || !FSP_FileExists(requestedDataDir) ||
                     FSP_DirExists(requestedDataDir)) &&
                    !m12_admit_dm2_directory_zips(status, gameIndex, roots,
                                                   rootCount, &progressCtx)) {
                    m12_scan_publish_cancelled_status(status, requestedDataDir, gameId);
                    return;
                }
#endif
                (void)m12_admit_dm2_fmtowns_archive(status, gameIndex,
                                                     roots, rootCount, requestedDataDir);
#ifndef FIRESTAFF_ASSET_STATUS_TESTING
                (void)m12_admit_dm2_amiga_archive(status, gameIndex,
                                                   roots, rootCount, requestedDataDir);
                (void)m12_admit_dm2_mac_archive(status, gameIndex,
                                                 roots, rootCount, requestedDataDir);
#endif
            }
        }
    }
    m12_select_dm1_archive_owner(status, gameIndex, requestedDataDir);
    m12_select_dm1_loose_file(status, gameIndex, requestedDataDir);
    m12_select_dm2_loose_file(status, gameIndex, requestedDataDir);
    m12_select_csb_english_loose_file(status, gameIndex, requestedDataDir);
    reqMatch = m12_fill_required_files(status,
                                       gameIndex,
                                       roots,
                                       rootCount,
                                       (options && options->looseFilesOnly) ||
                                       csbFmtownsAdmitted || dm1FmtownsAdmitted);
    /* Generic required-file discovery cannot enumerate ZIP -> ZIP -> ADF
     * members. Re-publish the same hash-verified source receipts after it
     * has reset the per-role rows. */
    if (strcmp(g_games[gameIndex].gameId, "dm1") == 0) {
        (void)m12_admit_dm1_amiga_archive_packages(
            status, gameIndex, roots, rootCount, requestedDataDir);
    }
    if (nexusArchiveAdmitted) {
        size_t requiredIndex;
        reqMatch = 1;
        for (requiredIndex = 0U;
             requiredIndex < status->requiredFileCounts[gameIndex];
             ++requiredIndex) {
            M12_AssetRequiredFileStatus *required =
                &status->requiredFiles[gameIndex][requiredIndex];
            if (required->roleId && strcmp(required->roleId, "data") == 0) {
                required->matched = 1;
                m12_copy_string(required->matchedPath,
                                sizeof(required->matchedPath),
                                status->versions[gameIndex][m12_nexus_version_index_for_md5(
                                    "cf158b32f342c168fc570d36a0f1c637")].matchedPath);
                m12_copy_string(required->sourcePath,
                                sizeof(required->sourcePath), required->matchedPath);
                m12_copy_string(required->matchedHash,
                                sizeof(required->matchedHash),
                                "cf158b32f342c168fc570d36a0f1c637");
            }
        }
    }
    if (strcmp(g_games[gameIndex].gameId, "nexus") == 0) {
        nexusCueAdmitted = m12_admit_nexus_cue_directory_sources(
            status, gameIndex, roots, rootCount);
        if (nexusCueAdmitted) reqMatch = 1;
    }
    if (strcmp(g_games[gameIndex].gameId, "dm1") == 0) {
        size_t requiredIndex;
        m12_publish_dm1_required_owner(status, gameIndex, 0);
        (void)m12_admit_dm1_atari_st_nested_archive(
            status, gameIndex, roots, rootCount, requestedDataDir);
        (void)m12_admit_dm1_amiga_archive_packages(
            status, gameIndex, roots, rootCount, requestedDataDir);
        reqMatch = status->requiredFileCounts[gameIndex] > 0U;
        for (requiredIndex = 0U;
             requiredIndex < status->requiredFileCounts[gameIndex];
             ++requiredIndex) {
            if (status->requiredFiles[gameIndex][requiredIndex].required &&
                !status->requiredFiles[gameIndex][requiredIndex].matched) {
                reqMatch = 0;
                break;
            }
        }
    }
    if (strcmp(g_games[gameIndex].gameId, "dm2") == 0) {
        size_t requiredIndex;
        m12_publish_dm2_pc_dos_required_files(status, gameIndex);
        m12_publish_dm2_fmtowns_required_files(status, gameIndex);
        m12_publish_dm2_mac_required_files(status, gameIndex);
#ifndef FIRESTAFF_ASSET_STATUS_TESTING
        m12_publish_dm2_amiga_required_files(status, gameIndex);
#endif
        reqMatch = status->requiredFileCounts[gameIndex] > 0U;
        for (requiredIndex = 0U;
             requiredIndex < status->requiredFileCounts[gameIndex];
             ++requiredIndex) {
            if (status->requiredFiles[gameIndex][requiredIndex].required &&
                !status->requiredFiles[gameIndex][requiredIndex].matched) {
                reqMatch = 0;
                break;
            }
        }
    } else if (strcmp(g_games[gameIndex].gameId, "csb") == 0) {
        size_t requiredIndex;
        m12_publish_csb_fmtowns_required_files(status, gameIndex,
                                                csbFmtownsAdmitted);
        m12_publish_csb_atari_required_files(status, gameIndex);
        reqMatch = status->requiredFileCounts[gameIndex] > 0U;
        for (requiredIndex = 0U;
             requiredIndex < status->requiredFileCounts[gameIndex];
             ++requiredIndex) {
            if (status->requiredFiles[gameIndex][requiredIndex].required &&
                !status->requiredFiles[gameIndex][requiredIndex].matched) {
                reqMatch = 0;
                break;
            }
        }
    }
    m12_prefer_dm2_loose_graphics_runtime_dir(status, gameIndex);
    m12_apply_required_game_availability(status, gameIndex, reqMatch);
    if (reqMatch) {
        status->originalFileCandidateFound = 1;
    }
    if (!m12_prepare_runtime_media_owner(status, gameIndex)) {
        m12_apply_required_game_availability(status, gameIndex, 0);
    }
    m12_prefer_dm2_loose_graphics_runtime_dir(status, gameIndex);
    m12_normalize_dm2_runtime_owner(status, gameIndex);
    m12_preserve_dm1_game_data_root(status, gameIndex);
    m12_report_dm1_selected_files(status, gameIndex, requestedDataDir);
    m12_admit_dm1_iigs(status, gameIndex, roots, rootCount, requestedDataDir, options);
    if (strcmp(gameId, "theron") == 0) {
        m12_refresh_theron_media_status(status, roots, rootCount);
        m12_refresh_theron_track02_loader_receipt(status);
    } else if (strcmp(gameId, "nexus") == 0) {
        m12_refresh_nexus_bpk_trailer_metadata(status, roots, rootCount);
    } else if (strcmp(gameId, "dm1") == 0) {
        m12_refresh_v22_modern_asset_status(status);
    }
    m12_scan_progress_finish(status, 1, 0);
}

const M12_AssetScanProgress* M12_AssetStatus_GetScanProgress(
    const M12_AssetStatus* status) {
    return status ? &status->scanProgress : NULL;
}

void M12_AssetStatus_RequestCancel(M12_AssetStatus* status) {
    if (!status) {
        return;
    }
    status->scanProgress.cancelRequested = 1;
}

int M12_AssetStatus_GameAvailable(const M12_AssetStatus* status,
                                  const char* gameId) {
    const M12_GameVersionSpec* gameSpec;
    int gameIndex;
    int available;
    int hasMatchedVersion = 0;
    int hasLaunchableVersion = 0;
    size_t i;
    if (!status || !gameId) {
        return 0;
    }
    if (strcmp(gameId, "dm1") == 0) {
        available = status->dm1Available;
    } else if (strcmp(gameId, "csb") == 0) {
        available = status->csbAvailable;
    } else if (strcmp(gameId, "dm2") == 0) {
        available = status->dm2Available;
    } else if (strcmp(gameId, "nexus") == 0) {
        available = status->nexusAvailable;
    } else if (strcmp(gameId, "theron") == 0) {
        available = status->theronAvailable;
    } else {
        return 0;
    }
    if (!available) return 0;

    /* Custom admission paths may publish availability before all version
     * receipts exist. Preserve that established behavior for an empty
     * catalogue snapshot, but once matched editions are present, require at
     * least one with a runtime launch boundary. */
    gameIndex = m12_game_index_from_id(gameId);
    gameSpec = m12_find_game_spec(gameId);
    if (gameIndex < 0 || !gameSpec) return available;
    for (i = 0U; i < gameSpec->versionCount; ++i) {
        if (!status->versions[gameIndex][i].matched) continue;
        hasMatchedVersion = 1;
        if (m12_version_is_launchable(gameId, &gameSpec->versions[i])) {
            hasLaunchableVersion = 1;
        }
    }
    return hasMatchedVersion ? hasLaunchableVersion : available;
}

const char* M12_AssetStatus_GetCSBLaunchBlockReason(
    const M12_AssetStatus* status) {
    if (!status || status->csbLaunchBlockReason[0] == '\0') {
        return "";
    }
    return status->csbLaunchBlockReason;
}

int M12_AssetStatus_HasOriginalFileCandidate(const M12_AssetStatus* status) {
    return status && status->originalFileCandidateFound ? 1 : 0;
}

int M12_AssetStatus_GameHasCompleteHashSet(const char* gameId) {
    const M12_GameVersionSpec* spec = m12_find_game_spec(gameId);
    return spec && spec->versionCount > 0U && spec->versions[0].md5 && spec->versions[0].md5[0] != 0 ? 1 : 0;
}

size_t M12_AssetStatus_GameKnownHashCount(const char* gameId) {
    const M12_GameVersionSpec* spec = m12_find_game_spec(gameId);
    size_t i;
    size_t count = 0U;
    if (!spec) {
        return 0U;
    }
    for (i = 0U; i < spec->versionCount; ++i) {
        if (spec->versions[i].md5 && spec->versions[i].md5[0] != 0) {
            ++count;
        }
    }
    return count;
}

size_t M12_AssetStatus_GameVerifiedFileCount(const char* gameId) {
    return m12_required_file_count_for_game(gameId);
}

size_t M12_AssetStatus_GameRequiredFileCount(const char* gameId) {
    return m12_required_file_count_for_game(gameId);
}

const char* M12_AssetStatus_GetDataDir(const M12_AssetStatus* status) {
    if (!status || status->dataDir[0] == '\0') {
        return ".";
    }
    return status->dataDir;
}

const char* M12_AssetStatus_GetRuntimeDataDir(const M12_AssetStatus* status,
                                              const char* gameId) {
    int gameIndex = m12_game_index_from_id(gameId);
    if (!status || gameIndex < 0 ||
        status->runtimeDataDirs[gameIndex][0] == '\0') {
        return M12_AssetStatus_GetDataDir(status);
    }
    return status->runtimeDataDirs[gameIndex];
}

int M12_AssetStatus_ResolveRuntimeDataDirForVersion(
    const M12_AssetStatus* status,
    const char* gameId,
    const char* versionId,
    char* outPath,
    size_t outPathSize) {
    int gameIndex;
    int versionIndex;
    const M12_AssetVersionStatus* version;
    const char* separator;
    size_t pathLength;
    if (!outPath || outPathSize == 0U) {
        return 0;
    }
    outPath[0] = '\0';
    if (!status || !gameId || !versionId) {
        return 0;
    }
    gameIndex = m12_game_index_from_id(gameId);
    versionIndex = M12_AssetStatus_FindVersionIndex(gameId, versionId);
    if (gameIndex < 0 || versionIndex < 0) {
        return 0;
    }
    version = &status->versions[gameIndex][versionIndex];
    if (!version->matched || version->matchedPath[0] == '\0') {
        return 0;
    }
    separator = strstr(version->matchedPath, "::");
    if (separator) {
        pathLength = (size_t)(separator - version->matchedPath);
        if (pathLength == 0U || pathLength >= outPathSize) {
            return 0;
        }
        memcpy(outPath, version->matchedPath, pathLength);
        outPath[pathLength] = '\0';
        return 1;
    }
    return FSP_ParentDir(outPath, outPathSize, version->matchedPath);
}

int M12_AssetStatus_PrepareDM1RuntimeVersion(
    const M12_AssetStatus* status, const char* versionId,
    char* outPath, size_t outPathSize) {
    int gameIndex = m12_game_index_from_id("dm1");
    int versionIndex;
    const M12_AssetVersionStatus* version;

    if (outPath && outPathSize) outPath[0] = '\0';
    if (!status || !versionId || !outPath || outPathSize == 0U ||
        gameIndex < 0) return 0;
    versionIndex = M12_AssetStatus_FindVersionIndex("dm1", versionId);
    if (versionIndex < 0) return 0;
    version = &status->versions[gameIndex][versionIndex];
    if (!version->matched || !version->matchedPath[0]) return 0;
    if (strcmp(versionId, "iigs20-en") == 0 || strcmp(versionId, "iigs21-en") == 0) {
#ifndef FIRESTAFF_ASSET_STATUS_TESTING
        DM1_V1_IigsInstallation* owner = calloc(1U, sizeof(*owner));
        int valid = owner && dm1_v1_iigs_installation_find(version->matchedPath,
            strcmp(versionId, "iigs21-en") == 0 ? 21 : 20, owner) == 1 &&
            strcmp(owner->graphics_path, version->matchedPath) == 0 &&
            strlen(owner->graphics_path) < outPathSize;
        if (valid) m12_copy_string(outPath, outPathSize, owner->graphics_path);
        free(owner);
        return valid;
#else
        return 0;
#endif
    }
    if (strcmp(versionId, "amiga36-multi") == 0 &&
        !m12_dm1_amiga36_package_ready(version->matchedPath, status->dm1DungeonLanguage)) return 0;
    if (strcmp(versionId, "fmtowns-en") == 0 ||
        strcmp(versionId, "fmtowns-ja") == 0) {
        return M12_AssetStatus_MaterializeDM1FmtownsRuntimeVersion(
            status, versionId, outPath, outPathSize);
    }
    if ((M12_AssetStatus_GetVersionArchitecture("dm1", (size_t)versionIndex) ==
             M12_ARCH_ATARI_ST ||
         M12_AssetStatus_GetVersionArchitecture("dm1", (size_t)versionIndex) ==
             M12_ARCH_AMIGA) && m12_path_is_virtual_asset(version->matchedPath)) {
        const char* last = NULL;
        const char* separator = strstr(version->matchedPath, "::");
        while (separator) {
            last = separator;
            separator = strstr(separator + 2, "::");
        }
        if (!last || (size_t)(last - version->matchedPath) >= outPathSize) return 0;
        memcpy(outPath, version->matchedPath, (size_t)(last - version->matchedPath));
        outPath[last - version->matchedPath] = '\0';
        return 1;
    }
    if (M12_AssetStatus_GetVersionArchitecture("dm1", (size_t)versionIndex) ==
            M12_ARCH_ATARI_ST && FSP_FileExists(version->matchedPath) &&
        !FSP_DirExists(version->matchedPath)) {
        m12_copy_string(outPath, outPathSize, version->matchedPath);
        return 1;
    }
    if (!m12_path_is_virtual_asset(version->matchedPath)) {
        return M12_AssetStatus_ResolveRuntimeDataDirForVersion(
            status, "dm1", versionId, outPath, outPathSize);
    }
    /* DOS ZIP members stay virtual. M11 derives the sibling DUNGEON.DAT
     * from this verified GRAPHICS.DAT member and reads both into bounded RAM;
     * never create an asset-cache copy of user-owned original media. */
    if (strlen(version->matchedPath) >= outPathSize) return 0;
    memcpy(outPath, version->matchedPath, strlen(version->matchedPath) + 1U);
    return 1;
}

int M12_AssetStatus_MaterializeCSBRuntimeVersion(
    const M12_AssetStatus* status, const char* versionId,
    char* outPath, size_t outPathSize) {
#if !defined(FIRESTAFF_DEVELOPMENT_MEDIA_EXTRACTION)
    /* Compatibility entry point for callers predating the no-extraction
     * policy.  Production must retain the source owner exactly as the normal
     * CSB launch path does; the retired cache implementation below is kept
     * only as unreachable historical code for source archaeology. */
    return M12_AssetStatus_PrepareCSBRuntimeVersion(status, versionId,
                                                    outPath, outPathSize);
#else
    int gameIndex = m12_game_index_from_id("csb");
    int versionIndex;
    const M12_AssetVersionStatus* version;
    char userDataDir[M12_ASSET_DATA_DIR_CAPACITY];
    char cacheRoot[M12_ASSET_DATA_DIR_CAPACITY];
    char cacheLeaf[64];
    char graphicsPath[M12_ASSET_DATA_DIR_CAPACITY];
    char dungeonPath[M12_ASSET_DATA_DIR_CAPACITY];
    char copiedMd5[M12_ASSET_MD5_CAPACITY];
    M12_AssetRequiredFileStatus selectedGraphics;
    const M12_AssetRequiredFileStatus* dungeon = NULL;
    const char* expectedDungeonMd5 = NULL;
    size_t i;

    if (outPath && outPathSize) outPath[0] = '\0';
    if (!status || !versionId || !outPath || outPathSize == 0U ||
        gameIndex < 0) return 0;
    versionIndex = M12_AssetStatus_FindVersionIndex("csb", versionId);
    if (versionIndex < 0) return 0;
    version = &status->versions[gameIndex][versionIndex];
    if (!version->matched || !version->matchedPath[0]) {
        if (outPathSize) outPath[0] = '\0';
        return 0;
    }
    if ((strcmp(versionId, "fmtowns-en") == 0 ||
         strcmp(versionId, "fmtowns-ja") == 0) &&
        m12_path_is_virtual_asset(version->matchedPath)) {
        const char* separator = strstr(version->matchedPath, "::");
        size_t archiveLength;
        /* Keep the selected original archive as the runtime source.  The
         * CSB FM Towns boot path inflates its IMG/BIN in RAM; materializing
         * FMTOWNS.IMG here would create a needless half-gigabyte disk copy. */
        if (!separator || (archiveLength = (size_t)(separator - version->matchedPath)) == 0U ||
            archiveLength >= outPathSize) {
            return 0;
        }
        memcpy(outPath, version->matchedPath, archiveLength);
        outPath[archiveLength] = '\0';
        return 1;
    }
    if (
        !FSP_GetUserDataDir(userDataDir, sizeof(userDataDir)) ||
        !FSP_JoinPath(cacheRoot, sizeof(cacheRoot), userDataDir,
                      "asset-cache") ||
        snprintf(cacheLeaf, sizeof(cacheLeaf), "csb-%s", versionId) < 0 ||
        !FSP_JoinPath(outPath, outPathSize, cacheRoot, cacheLeaf) ||
        !FSP_CreateDirectoryRecursive(outPath)) {
        if (outPathSize) outPath[0] = '\0';
        return 0;
    }
    if (strcmp(versionId, "fmtowns-en") == 0 ||
        strcmp(versionId, "fmtowns-ja") == 0) {
        if (!m12_path_is_virtual_asset(version->matchedPath)) {
            if (!m12_materialize_csb_fmtowns_loose_runtime_cache(
                    version, outPath)) {
                outPath[0] = '\0';
                return 0;
            }
            return 1;
        }
        /* Handled above so this branch only retains the loose-media path. */
        return 0;
    }

    /* All non-FM-Towns CSB ports share the authenticated original dungeon
     * payload.  The selected GRAPHICS.DAT still determines the executable
     * edition and presentation bank, so never take it from the scanner's
     * first matched required-file row.  ReDMCSB COMPILE.H 199-243 keeps the
     * Amiga, Atari and PC program families distinct even where dungeon bytes
     * coincide. */
    expectedDungeonMd5 = "6695d2acebce49f95db1d8f3a5c733de";
#ifdef FIRESTAFF_ASSET_STATUS_TESTING
    if (g_m12TestCsbDungeonMd5[0] != '\0') {
        expectedDungeonMd5 = g_m12TestCsbDungeonMd5;
    }
#endif
    for (i = 0U; i < status->requiredFileCounts[gameIndex]; ++i) {
        const M12_AssetRequiredFileStatus* candidate =
            &status->requiredFiles[gameIndex][i];
        if (candidate->matched && candidate->roleId &&
            strcmp(candidate->roleId, "dungeon") == 0 &&
            strcmp(candidate->matchedHash, expectedDungeonMd5) == 0) {
            dungeon = candidate;
            break;
        }
    }
    memset(&selectedGraphics, 0, sizeof(selectedGraphics));
    selectedGraphics.matched = 1;
    m12_copy_string(selectedGraphics.matchedPath,
                    sizeof(selectedGraphics.matchedPath),
                    version->matchedPath);
    /* A31E's graphics digest is shared with PC34, so its dungeon must be
     * materialized from the same ADF receipt.  Selecting the first matching
     * required-file row could otherwise cross-bind a different CSB package.
     * ReDMCSB COMPILE.H:199-243 keeps those media families distinct. */
    if (strcmp(versionId, "amiga31-en") == 0 ||
        strcmp(versionId, "amiga31-multi") == 0) {
        static const char* const dungeonNames[] = {
            "Dungeon.DAT", "dungeon.dat", NULL
        };
        int dungeonNameIndex;
        if (!FSP_JoinPath(graphicsPath, sizeof(graphicsPath), outPath,
                          "GRAPHICS.DAT") ||
            !FSP_JoinPath(dungeonPath, sizeof(dungeonPath), outPath,
                          "DUNGEON.DAT") ||
            !m12_materialize_required_file(&selectedGraphics, graphicsPath) ||
            !m12_file_md5_hex(graphicsPath, copiedMd5) ||
            strcmp(copiedMd5, version->matchedMd5) != 0) {
            (void)remove(graphicsPath);
            outPath[0] = '\0';
            return 0;
        }
        for (dungeonNameIndex = 0;
             dungeonNames[dungeonNameIndex] != NULL;
             ++dungeonNameIndex) {
            if (m12_materialize_optional_for_cache_seed(
                    version->matchedPath, dungeonNames[dungeonNameIndex],
                    dungeonPath) &&
                m12_file_md5_hex(dungeonPath, copiedMd5) &&
                strcmp(copiedMd5, expectedDungeonMd5) == 0) {
                m12_materialize_csb_startup_optional_cache(version->matchedPath,
                                                           outPath, versionId, 0);
                if (strcmp(versionId, "amiga31-en") == 0 &&
                    !m12_csb_amiga_a31e_program_receipt_ready(outPath)) {
                    outPath[0] = '\0';
                    return 0;
                }
                return 1;
            }
            (void)remove(dungeonPath);
        }
        (void)remove(graphicsPath);
        outPath[0] = '\0';
        return 0;
    }
    if (!FSP_JoinPath(graphicsPath, sizeof(graphicsPath), outPath,
                      "GRAPHICS.DAT") ||
        !FSP_JoinPath(dungeonPath, sizeof(dungeonPath), outPath,
                      "DUNGEON.DAT") ||
        !m12_materialize_required_file(&selectedGraphics, graphicsPath)) {
        outPath[0] = '\0';
        return 0;
    }
    if (!m12_file_md5_hex(graphicsPath, copiedMd5) ||
        strcmp(copiedMd5, version->matchedMd5) != 0) {
        (void)remove(graphicsPath);
        (void)remove(dungeonPath);
        outPath[0] = '\0';
        return 0;
    }
    /* Bind the dungeon to the selected edition first.  M12's generic launch
     * cache is allowed to reflect another verified edition in a broad root
     * (for example FM Towns), so its required-file row is provenance, not an
     * authority for an Atari/Amiga/PC version picker.  ReDMCSB COMPILE.H
     * 199-243 keeps those executable-media families separate. */
    if (m12_materialize_optional_for_cache_seed(version->matchedPath,
                                                "DUNGEON.DAT", dungeonPath) &&
        m12_file_md5_hex(dungeonPath, copiedMd5) &&
        strcmp(copiedMd5, expectedDungeonMd5) == 0) {
        m12_materialize_csb_startup_optional_cache(
            version->matchedPath, outPath,
            (strcmp(versionId, "amiga35-en") == 0 ||
             strcmp(versionId, "amiga35-multi") == 0) ? versionId : NULL,
            strncmp(versionId, "st20-21-", 8) == 0);
        return 1;
    }
    (void)remove(dungeonPath);
    if (!dungeon || !m12_materialize_required_file(dungeon, dungeonPath) ||
        !m12_file_md5_hex(dungeonPath, copiedMd5) ||
        strcmp(copiedMd5, expectedDungeonMd5) != 0) {
        (void)remove(graphicsPath);
        (void)remove(dungeonPath);
        outPath[0] = '\0';
        return 0;
    }
    m12_materialize_csb_startup_optional_cache(
        version->matchedPath, outPath,
        (strcmp(versionId, "amiga35-en") == 0 ||
         strcmp(versionId, "amiga35-multi") == 0) ? versionId : NULL,
        strncmp(versionId, "st20-21-", 8) == 0);
    return 1;
#endif
}

#if defined(FIRESTAFF_DEVELOPMENT_MEDIA_EXTRACTION)
static int m12_csb_fmtowns_cached_runtime_is_complete(
    const M12_AssetVersionStatus *version, char *outPath, size_t outPathSize)
{
    const char *expectedDungeonMd5;
    const char *expectedMiniMd5;
    const char *dataDirectory;
    char userDataDir[M12_ASSET_DATA_DIR_CAPACITY];
    char cacheRoot[M12_ASSET_DATA_DIR_CAPACITY];
    char cacheLeaf[64];
    char dataPath[M12_ASSET_DATA_DIR_CAPACITY];
    char path[M12_ASSET_DATA_DIR_CAPACITY];
    char md5[M12_ASSET_MD5_CAPACITY];

    if (outPath && outPathSize) outPath[0] = '\0';
    if (!version || !version->versionId || !version->matchedMd5[0] ||
        !outPath || outPathSize == 0U ||
        (strcmp(version->versionId, "fmtowns-en") != 0 &&
         strcmp(version->versionId, "fmtowns-ja") != 0) ||
        !FSP_GetUserDataDir(userDataDir, sizeof(userDataDir)) ||
        !FSP_JoinPath(cacheRoot, sizeof(cacheRoot), userDataDir,
                      "asset-cache") ||
        snprintf(cacheLeaf, sizeof(cacheLeaf), "csb-%s",
                 version->versionId) < 0 ||
        !FSP_JoinPath(outPath, outPathSize, cacheRoot, cacheLeaf)) {
        return 0;
    }
    expectedDungeonMd5 = strcmp(version->versionId, "fmtowns-en") == 0
        ? "83c56cf1b779e7460a55c9299ebeb04b"
        : "7ca51c17ef8bd542ca5f0273672ec1a5";
    expectedMiniMd5 = strcmp(version->versionId, "fmtowns-en") == 0
        ? "a5a82d0bda4c6ac7d55f63a7b4ca3862"
        : "dcac9931a5a1f1fd5fbb99ebb89e68d0";
    dataDirectory = strcmp(version->versionId, "fmtowns-en") == 0
        ? "CDATA" : "CJDATA";
    if (!FSP_JoinPath(path, sizeof(path), outPath, "GRAPHICS.DAT") ||
        !m12_file_md5_hex(path, md5) || strcmp(md5, version->matchedMd5) != 0 ||
        !FSP_JoinPath(path, sizeof(path), outPath, "DUNGEON.DAT") ||
        !m12_file_md5_hex(path, md5) || strcmp(md5, expectedDungeonMd5) != 0 ||
        !FSP_JoinPath(dataPath, sizeof(dataPath), outPath, dataDirectory) ||
        !FSP_JoinPath(path, sizeof(path), dataPath, "MINI.DAT") ||
        !m12_file_md5_hex(path, md5) || strcmp(md5, expectedMiniMd5) != 0) {
        outPath[0] = '\0';
        return 0;
    }
    return 1;
}
#endif

int M12_AssetStatus_PrepareCSBRuntimeVersion(
    const M12_AssetStatus* status, const char* versionId,
    char* outPath, size_t outPathSize) {
    int gameIndex = m12_game_index_from_id("csb");
    int versionIndex;
    const M12_AssetVersionStatus* version;

    if (outPath && outPathSize) outPath[0] = '\0';
    if (!status || !versionId || !outPath || outPathSize == 0U ||
        gameIndex < 0) {
        return 0;
    }
    versionIndex = M12_AssetStatus_FindVersionIndex("csb", versionId);
    if (versionIndex < 0) return 0;
    version = &status->versions[gameIndex][versionIndex];
    if (!version->matched || version->matchedPath[0] == '\0') return 0;

    /* A loose package was already verified in place.  Packed media keeps its
     * original container identity too: CSB's native boot reader opens its
     * selected members in bounded RAM, so launcher handoff must not create a
     * duplicate asset-cache tree for Atari STX, Amiga ZIP or FM Towns ZIP.
     *
     * F31 is the exception: its matched GRAPHICS.DAT lives below CDATA or
     * CJDATA, whereas AUTOEXEC/TITLE.ANM/SWITCHTW and the language program
     * are owned by the disc root.  Resolving a loose match to its parent
     * therefore hands M11 only CDATA/CJDATA and makes an otherwise verified
     * direct CLI/menu launch fail before TITLE.ANM.  Use the same selected,
     * hash-checked F31 cache as the archive route; it preserves the complete
     * source package without letting English and Japanese siblings bleed
     * into one another. */
    if (strcmp(versionId, "fmtowns-en") == 0 ||
        strcmp(versionId, "fmtowns-ja") == 0) {
        if (m12_path_is_virtual_asset(version->matchedPath)) {
            return m12_source_runtime_root(version->matchedPath, outPath,
                                           outPathSize);
        }
        /* A source extraction can expose GRAPHICS.DAT either at the disc
         * root or below CDATA/CJDATA. Keep the root that owns TITLE.ANM and
         * CHTWE/CHTWJ in both layouts; blindly walking up twice escapes a
         * flattened extraction when the scanner matched its root copy. */
        if (!FSP_ParentDir(outPath, outPathSize, version->matchedPath)) {
            return 0;
        }
        if (m12_ascii_equals_ignore_case(m12_path_leaf(outPath), "CDATA") ||
            m12_ascii_equals_ignore_case(m12_path_leaf(outPath), "CJDATA")) {
            return FSP_ParentDir(outPath, outPathSize, outPath);
        }
        return 1;
    }
    /* A directly selected ST/STX/MSA image is a native filesystem object,
     * not a loose DATA directory.  Retain the image itself so the CSB boot
     * scanner can ask its Atari media reader for GRAPHICS/DUNGEON virtual
     * members; resolving its parent would silently select unrelated media. */
    if (M12_AssetStatus_GetVersionArchitecture("csb", (size_t)versionIndex) ==
            M12_ARCH_ATARI_ST &&
        FSP_FileExists(version->matchedPath) &&
        !FSP_DirExists(version->matchedPath)) {
        m12_copy_string(outPath, outPathSize, version->matchedPath);
        return 1;
    }
    if (!m12_path_is_virtual_asset(version->matchedPath)) {
        return M12_AssetStatus_ResolveRuntimeDataDirForVersion(
            status, "csb", versionId, outPath, outPathSize);
    }
    return m12_source_runtime_root(version->matchedPath, outPath, outPathSize);
}

int M12_AssetStatus_MaterializeDM1FmtownsRuntimeVersion(
    const M12_AssetStatus* status, const char* versionId,
    char* outPath, size_t outPathSize) {
    int gameIndex = m12_game_index_from_id("dm1");
    int versionIndex;
    const M12_AssetVersionStatus* version;
    if (outPath && outPathSize) outPath[0] = '\0';
    if (!status || !versionId || !outPath || outPathSize == 0U || gameIndex < 0)
        return 0;
    versionIndex = M12_AssetStatus_FindVersionIndex("dm1", versionId);
    if (versionIndex < 0) return 0;
    version = &status->versions[gameIndex][versionIndex];
    /* API-compatible name: the native FM Towns route no longer
     * materializes. M11 owns selected ZIP/CD reads and keeps members in RAM. */
    if (!version->matched ||
        !m12_source_runtime_root(version->matchedPath, outPath, outPathSize)) {
        outPath[0] = '\0';
        return 0;
    }
    return 1;
}

const char* M12_AssetStatus_GetLegacyFallbackDir(const M12_AssetStatus* status) {
    if (!status || status->legacyFallbackDir[0] == '\0') {
        return "";
    }
    return status->legacyFallbackDir;
}

const char* M12_AssetStatus_GetVersionSourceMd5(const char* gameId, size_t index) {
    const M12_GameVersionSpec* spec = m12_find_game_spec(gameId);
    return spec && index < spec->versionCount ? spec->versions[index].md5 : NULL;
}

size_t M12_AssetStatus_GetVersionCount(const char* gameId) {
    const M12_GameVersionSpec* spec = m12_find_game_spec(gameId);
    return spec ? spec->versionCount : 0U;
}

const char* const* M12_AssetStatus_GetVersionCandidateNames(
    const char* gameId, size_t index) {
    const M12_GameVersionSpec* spec = m12_find_game_spec(gameId);
    return spec && index < spec->versionCount
        ? spec->versions[index].names : NULL;
}

const M12_AssetVersionStatus* M12_AssetStatus_GetVersion(const M12_AssetStatus* status,
                                                         const char* gameId,
                                                         size_t index) {
    int gameIndex = m12_game_index_from_id(gameId);
    size_t count = M12_AssetStatus_GetVersionCount(gameId);
    if (!status || gameIndex < 0 || index >= count) {
        return NULL;
    }
    return &status->versions[gameIndex][index];
}

const M12_AssetVersionStatus* M12_AssetStatus_GetFirstMatchedVersion(const M12_AssetStatus* status,
                                                                    const char* gameId) {
    int gameIndex = m12_game_index_from_id(gameId);
    size_t i;
    size_t count;
    if (!status || gameIndex < 0) {
        return NULL;
    }
    count = M12_AssetStatus_GetVersionCount(gameId);
    for (i = 0U; i < count; ++i) {
        const M12_AssetVersionStatus* v = &status->versions[gameIndex][i];
        if (v->matched && v->matchedPath[0] != '\0') {
            return v;
        }
    }
    return NULL;
}

size_t M12_AssetStatus_GetRequiredFileCount(const M12_AssetStatus* status,
                                            const char* gameId) {
    int gameIndex = m12_game_index_from_id(gameId);
    if (!status || gameIndex < 0) {
        return 0U;
    }
    return status->requiredFileCounts[gameIndex];
}

const M12_AssetRequiredFileStatus* M12_AssetStatus_GetRequiredFile(const M12_AssetStatus* status,
                                                                   const char* gameId,
                                                                   size_t index) {
    int gameIndex = m12_game_index_from_id(gameId);
    if (!status || gameIndex < 0 ||
        index >= status->requiredFileCounts[gameIndex]) {
        return NULL;
    }
    return &status->requiredFiles[gameIndex][index];
}

const M12_NexusBpkTrailerMetadata* M12_AssetStatus_GetNexusBpkTrailerMetadata(
    const M12_AssetStatus* status) {
    return status ? &status->nexusBpkTrailer : NULL;
}

int M12_AssetStatus_FindVersionIndex(const char* gameId, const char* versionId) {
    const M12_GameVersionSpec* spec = m12_find_game_spec(gameId);
    size_t i;
    if (!spec || !versionId) {
        return -1;
    }
    for (i = 0U; i < spec->versionCount; ++i) {
        if (strcmp(spec->versions[i].versionId, versionId) == 0) {
            return (int)i;
        }
    }
    return -1;
}

const FirestaffTheronMediaStatus* M12_AssetStatus_GetTheronMediaStatus(
    const M12_AssetStatus* status) {
    return status ? &status->theronMedia : NULL;
}

const char* M12_AssetStatus_GetTheronLaunchMediaPath(
    const M12_AssetStatus* status) {
    int theronIndex = m12_game_index_from_id("theron");
    const M12_AssetVersionStatus* version;
    size_t i;
    if (!status || theronIndex < 0) {
        return NULL;
    }
    version = m12_first_matched_version(status, theronIndex);
    if (!version) {
        return NULL;
    }
    for (i = 0U; i < M12_AssetStatus_GetVersionCount("theron"); ++i) {
        if (&status->versions[theronIndex][i] == version) {
            return M12_AssetStatus_GetTheronLaunchMediaPathForVersion(status, i);
        }
    }
    return NULL;
}

const char* M12_AssetStatus_GetTheronLaunchMediaPathForVersion(
    const M12_AssetStatus* status, size_t versionIndex) {
    int theronIndex = m12_game_index_from_id("theron");
    const M12_AssetVersionStatus* version;
    if (!status || theronIndex < 0) {
        return NULL;
    }
    version = M12_AssetStatus_GetVersion(status, "theron", versionIndex);
    if (!version || !version->matched || version->matchedPath[0] == '\0') {
        return NULL;
    }
    /* Preserve an explicitly selected, hash-bound CUE across menu rescans.
     * The catalogue may match its materialized Track 02 payload instead of
     * the CUE itself; losing this receipt here also loses authentic Track 01
     * CDDA and other sibling-disc provenance at the M12→M11 handoff. */
    if (status->theronCampaignMedia.status ==
            THERON_V1_TRACK02_CAMPAIGN_MEDIA_READY &&
        status->theronCampaignMedia.source ==
            THERON_V1_TRACK02_CAMPAIGN_MEDIA_SOURCE_CUE &&
        status->theronCampaignMedia.direct_media.cue_consumed &&
        status->theronCampaignMedia.direct_media.media_path[0] &&
        strcmp(status->theronCampaignMedia.track02_md5,
               version->matchedMd5) == 0) {
        const char* extension = strrchr(
            status->theronCampaignMedia.direct_media.media_path, '.');
        if (extension && m12_ascii_equals_ignore_case(extension, ".cue")) {
            return status->theronCampaignMedia.direct_media.media_path;
        }
    }
    /* A paired, hash-verified CUE stays the launch provenance; the boot
     * handoff resolves it back to the verified payload. 1750ad9ea dropped
     * this and leaked the raw payload path as the launch media. */
    if (status->theronMedia.paired_track01_track02 &&
        status->theronMedia.cue_path[0] != '\0' &&
        status->theronMedia.track02_path[0] != '\0') {
        if (version && strcmp(version->matchedPath,
                              status->theronMedia.track02_path) == 0) {
            return status->theronMedia.cue_path;
        }
    }
    return version->matchedPath;
}

const Theron_Track02StartupLoaderReceipt*
M12_AssetStatus_GetTheronTrack02LoaderReceipt(const M12_AssetStatus* status) {
    return status ? &status->theronTrack02LoaderReceipt : NULL;
}

const Theron_V1Track02CampaignMediaDiscoveryReceipt*
M12_AssetStatus_GetTheronCampaignMedia(const M12_AssetStatus* status) {
    return status ? &status->theronCampaignMedia : NULL;
}

int M12_AssetStatus_TheronCampaignMediaLaunchReady(const M12_AssetStatus* status) {
    return status && status->theronCampaignMediaLaunchReady;
}

/* Returns 1 if the V2.2 Modern Graphics asset pack is installed and
 * valid (critical shape categories present), 0 otherwise.
 * Set during M12_AssetStatus_Scan(). */
int M12_AssetStatus_V22ModernAssetsInstalled(const M12_AssetStatus* status) {
    return status ? status->v22_modern_assets_installed : 0;
}

int M12_AssetStatus_GetVersionArchitecture(const char* gameId, size_t index) {
    const M12_GameVersionSpec* spec = m12_find_game_spec(gameId);
    if (!spec || index >= spec->versionCount) return M12_ARCH_AUTO;
    return spec->versions[index].architecture;
}

const char* M12_AssetStatus_GetVersionId(const char* gameId, size_t index) {
    const M12_GameVersionSpec* spec = m12_find_game_spec(gameId);
    if (!spec || index >= spec->versionCount) return NULL;
    return spec->versions[index].versionId;
}

const char* M12_Architecture_Label(int architecture) {
    switch (architecture) {
    case M12_ARCH_AUTO:      return "Auto";
    case M12_ARCH_PC:        return "PC";
    case M12_ARCH_AMIGA:     return "Amiga";
    case M12_ARCH_ATARI_ST:  return "Atari ST";
    case M12_ARCH_FM_TOWNS:  return "FM Towns";
    case M12_ARCH_MAC:       return "Macintosh";
    case M12_ARCH_X68000:    return "X68000 (unsupported)";
    case M12_ARCH_PC98:      return "PC-9801";
    case M12_ARCH_PCE:       return "PC Engine";
    case M12_ARCH_SATURN:    return "Saturn";
    case M12_ARCH_APPLE_IIGS: return "Apple IIGS";
    default:                 return "Unknown";
    }
}

const char* M12_Architecture_ShortLabel(int architecture) {
    switch (architecture) {
    case M12_ARCH_AUTO:      return "Auto";
    case M12_ARCH_PC:        return "PC";
    case M12_ARCH_AMIGA:     return "Amiga";
    case M12_ARCH_ATARI_ST:  return "ST";
    case M12_ARCH_FM_TOWNS:  return "FMT";
    case M12_ARCH_MAC:       return "Mac";
    case M12_ARCH_X68000:    return "X68k off";
    case M12_ARCH_PC98:      return "PC-9801";
    case M12_ARCH_PCE:       return "PCE";
    case M12_ARCH_SATURN:    return "Saturn";
    case M12_ARCH_APPLE_IIGS: return "IIGS";
    default:                 return "?";
    }
}

static int m12_version_is_launchable(const char *gameId,
                                     const M12_VersionSpec *version)
{
    /* A version is selectable only after the scanner has verified its own
     * required media.  A31E is no longer an exception: COMPILE.H:199-213
     * gives it the distinct BJELoad_R -> APPB.FTL C03_GAME route, which M11
     * now binds from its version-private ADF materialisation.  Catalogue
     * order may therefore select A31E without borrowing A31M media.
     * ReDMCSB COMPILE.H:199-213, 246-269. */
    if (!gameId || !version || !version->versionId ||
        version->architecture == M12_ARCH_X68000) return 0;
    /* The PC-9801 demo is preserved in the inventory but has no runtime
     * launch boundary. */
    if (version->architecture == M12_ARCH_PC98) {
        return 0;
    }
    return 1;
}

int M12_AssetStatus_GameSupportsArchitecture(const char* gameId,
                                             int architecture) {
    const M12_GameVersionSpec* spec = m12_find_game_spec(gameId);
    size_t i;
    if (!spec || architecture == M12_ARCH_AUTO) return 0;
    for (i = 0U; i < spec->versionCount; ++i) {
        if (spec->versions[i].architecture == architecture &&
            m12_version_is_launchable(gameId, &spec->versions[i])) {
            return 1;
        }
    }
    return 0;
}

/* The DMWeb preservation collection selected as one source contains several
 * Atari releases, including a cracked MSA image alongside the catalogued
 * English STX release. Prefer the explicitly authenticated ST 1.1 STX when
 * that collection is the selected source. This keeps AUTO/platform fallback
 * from binding the neighboring cracked disk merely because its catalogue row
 * appears first. */
static int m12_dm1_atari_st_reference_version_index(
    const M12_AssetStatus *status, const M12_GameVersionSpec *spec,
    int gameIndex) {
    size_t i;
    if (!status || !spec || gameIndex < 0 ||
        strcmp(spec->gameId, "dm1") != 0) return -1;
    for (i = 0U; i < spec->versionCount &&
                  i < M12_ASSET_MAX_VERSIONS_PER_GAME; ++i) {
        const M12_AssetVersionStatus *version = &status->versions[gameIndex][i];
        if (spec->versions[i].versionId &&
            strcmp(spec->versions[i].versionId, "st11-en") == 0 &&
            version->matched &&
            strstr(version->matchedPath,
                   "Game,Dungeon_Master,Atari_ST,Software.7z::Floppy Disks STX/") &&
            strstr(version->matchedPath,
                   "Dungeon Master for Atati ST v1.1 (English).stx::GRAPHICS.DAT")) {
            return (int)i;
        }
    }
    return -1;
}

int M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
    const M12_AssetStatus* status, const char* gameId, int architecture) {
    const M12_GameVersionSpec* spec;
    int gameIndex;
    size_t i;
    static const int pcFirstAutoPriority[] = {
        /* Other games retain their existing catalogue priority. */
        M12_ARCH_PC, M12_ARCH_MAC, M12_ARCH_AMIGA, M12_ARCH_ATARI_ST, M12_ARCH_FM_TOWNS,
        M12_ARCH_PCE, M12_ARCH_SATURN, M12_ARCH_APPLE_IIGS
    };
    static const int dm1AutoPriority[] = {
        M12_ARCH_FM_TOWNS, M12_ARCH_PC, M12_ARCH_AMIGA,
        M12_ARCH_ATARI_ST, M12_ARCH_MAC, M12_ARCH_PCE,
        M12_ARCH_SATURN, M12_ARCH_APPLE_IIGS
    };
    static const int dm2AutoPriority[] = {
        /* DM2 defaults to its authenticated FM Towns edition whenever that
         * media is available, regardless of host. Explicit --platform still
         * selects the requested edition. */
        M12_ARCH_FM_TOWNS,
#if defined(__APPLE__) && TARGET_OS_OSX
        M12_ARCH_MAC,
#endif
        M12_ARCH_PC,
#if !defined(__APPLE__) || !TARGET_OS_OSX
        M12_ARCH_MAC,
#endif
        M12_ARCH_AMIGA, M12_ARCH_ATARI_ST, M12_ARCH_PCE,
        M12_ARCH_SATURN, M12_ARCH_APPLE_IIGS
    };
    static const int csbAutoPriority[] = {
        /* Chaos Strikes Back was never released for DOS.  Its original
         * routes in Firestaff's authenticated catalogue are Amiga, FM Towns
         * and Atari ST. Prefer authenticated FM Towns media when no platform
         * was requested. Never let an internal PC34-compatibility row
         * or an unsupported architecture become an AUTO launch target.
         * DMWeb's platform matrix and the original media catalogue are the
         * authority here, not the shared GRAPHICS.DAT hash. */
        M12_ARCH_FM_TOWNS, M12_ARCH_AMIGA, M12_ARCH_ATARI_ST
    };
    const int *autoPriority = pcFirstAutoPriority;
    size_t autoPriorityCount = sizeof(pcFirstAutoPriority) /
                               sizeof(pcFirstAutoPriority[0]);

    if (!status || !gameId) return -1;
    spec = m12_find_game_spec(gameId);
    gameIndex = m12_game_index_from_id(gameId);
    if (!spec || gameIndex < 0) return -1;

    if (architecture == M12_ARCH_AUTO) {
        size_t p;
        if (strcmp(gameId, "dm1") == 0) {
            autoPriority = dm1AutoPriority;
            autoPriorityCount = sizeof(dm1AutoPriority) /
                                sizeof(dm1AutoPriority[0]);
        } else if (strcmp(gameId, "csb") == 0) {
            autoPriority = csbAutoPriority;
            autoPriorityCount = sizeof(csbAutoPriority) /
                                sizeof(csbAutoPriority[0]);
        }
        else if (strcmp(gameId, "dm2") == 0) {
            autoPriority = dm2AutoPriority;
            autoPriorityCount = sizeof(dm2AutoPriority) /
                                sizeof(dm2AutoPriority[0]);
        }
        for (p = 0U; p < autoPriorityCount; ++p) {
            if (autoPriority[p] == M12_ARCH_ATARI_ST) {
                int preferred = m12_dm1_atari_st_reference_version_index(
                    status, spec, gameIndex);
                if (preferred >= 0) return preferred;
            }
            for (i = 0U; i < spec->versionCount; ++i) {
                if (spec->versions[i].architecture == autoPriority[p] &&
                    i < M12_ASSET_MAX_VERSIONS_PER_GAME &&
                    status->versions[gameIndex][i].matched &&
                    m12_version_is_launchable(gameId, &spec->versions[i])) {
                    return (int)i;
                }
            }
        }
        return -1;
    }

    if (architecture == M12_ARCH_ATARI_ST) {
        int preferred = m12_dm1_atari_st_reference_version_index(
            status, spec, gameIndex);
        if (preferred >= 0) return preferred;
    }

    for (i = 0U; i < spec->versionCount; ++i) {
        if (spec->versions[i].architecture == architecture &&
            i < M12_ASSET_MAX_VERSIONS_PER_GAME &&
            status->versions[gameIndex][i].matched &&
            m12_version_is_launchable(gameId, &spec->versions[i])) {
            return (int)i;
        }
    }
    return -1;
}

int M12_AssetStatus_GameHasMatchedArchitecture(
    const M12_AssetStatus* status, const char* gameId, int architecture) {
    return M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
        status, gameId, architecture) >= 0;
}
