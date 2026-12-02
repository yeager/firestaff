/* Original-media M12 picker persistence through DM1, CSB, and DM2 launch.
 * This is opt-in because it needs the operator's unmodified game archives. */
#include "menu_startup_m12.h"
#include "m11_game_view.h"
#include "config_m12.h"
#include "fs_portable_compat.h"
#include "csb_v1_boot.h"
#include "dm2_v1_boot.h"
#include "render_sdl_m11.h"
#include "asset_find_by_hash.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

unsigned short G2157_;
unsigned char* G2159_puc_Bitmap_Source;
unsigned char* G2160_puc_Bitmap_Destination;

static int failures;
#define CHECK(c, m) do { if (!(c)) { fprintf(stderr, "FAIL: %s\n", m); ++failures; } } while (0)

static int copy_original_archive(const char* source, const char* destination) {
    unsigned char buffer[16384];
    FILE* input = source ? fopen(source, "rb") : NULL;
    FILE* output;
    size_t count;
    int ok = 1;
    if (!input) return 0;
    output = fopen(destination, "wb");
    if (!output) {
        fclose(input);
        return 0;
    }
    while ((count = fread(buffer, 1, sizeof(buffer), input)) > 0) {
        if (fwrite(buffer, 1, count, output) != count) {
            ok = 0;
            break;
        }
    }
    if (ferror(input)) ok = 0;
    if (fclose(input) != 0) ok = 0;
    if (fclose(output) != 0) ok = 0;
    return ok;
}

static void run_dm2_m12_dos_or_mac_handoff(M12_StartupMenuState* menu,
                                            const char* version_id,
                                            M12_Architecture architecture,
                                            DM2_Platform platform)
{
    int version_index = M12_AssetStatus_FindVersionIndex("dm2", version_id);
    const M12_AssetVersionStatus* version = version_index < 0 ? NULL :
        M12_AssetStatus_GetVersion(&menu->assetStatus, "dm2",
                                   (size_t)version_index);
    M12_LaunchIntent intent;
    M11_GameViewState* view;
    DM2_V1_BootProfile* profile;
    unsigned char framebuffer[320u * 200u];
    int dosPlatform = platform == DM2_PLATFORM_PC_EN ||
                      platform == DM2_PLATFORM_PC_FR;
    int frame;

    if (!version || !version->matched) {
        fprintf(stderr,
                "FAIL: selected root lacks authenticated dm2 %s media\n",
                version_id);
        ++failures;
        return;
    }

    menu->selectedIndex = 2;
    menu->activatedIndex = 2;
    menu->launchRequested = 1;
    menu->settings.graphicsIndex = M12_PRESENTATION_V1_ORIGINAL;
    menu->gameOptions[2].presentationModeIndex = M12_PRESENTATION_V1_ORIGINAL;
    menu->gameOptions[2].versionIndex = version_index;
    menu->gameOptions[2].architectureIndex = architecture;
    intent = M12_StartupMenu_GetLaunchIntent(menu);
    CHECK(intent.valid && intent.gameId && intent.versionId &&
          strcmp(intent.gameId, "dm2") == 0 &&
          strcmp(intent.versionId, version_id) == 0 &&
          intent.options.architectureIndex == (int)architecture,
          "M12 explicit DM2 platform produces an authenticated launch intent");
    if (failures) return;

    view = (M11_GameViewState*)SDL_calloc(1, sizeof(*view));
    CHECK(view != NULL, "allocate DM2 DOS or Mac game view");
    if (!view) return;
    M11_GameView_Init(view);
    CHECK(M11_GameView_OpenSelectedMenuEntry(view, menu) == 1,
          "DM2 DOS or Mac opens through the M12-selected M11 handoff");
    profile = (DM2_V1_BootProfile*)view->dm2BootProfile;
    CHECK(view->active && view->startedFromLauncher && profile &&
          profile->platform == platform,
          "M12 DM2 launch binds the selected original platform profile");
    if (view->active && profile && profile->platform == platform) {
        /* The probe accelerates presentation time while preserving each
         * original DOS MVE or Mac QuickTime frame and normal source inputs. */
        M11_GameView_SetBootProbeMode(view, 1);
        for (frame = 0; frame < 4000; ++frame) {
            int intro_active = dosPlatform ?
                view->dm2DosMveIntroActive : view->dm2MacMovieActive;
            if (!intro_active) break;
            memset(framebuffer, 0, sizeof(framebuffer));
            M11_GameView_Draw(view, framebuffer, 320, 200);
        }
        CHECK(view->dm2State.startup_menu_active &&
              !view->dm2State.level_loaded,
              "M12-selected DM2 intro reaches the original New Game menu");
        if (view->dm2State.startup_menu_active) {
            DM2_V1_StartupMenuPointerLayout layout = {0};
            CHECK(dm2_v1_boot_startup_menu_pointer_layout(profile, &layout) &&
                  layout.valid && layout.new_game.w > 0 &&
                  layout.new_game.h > 0,
                  "M12-selected DM2 menu exposes its original New Game target");
            if (layout.valid && layout.new_game.w > 0 &&
                layout.new_game.h > 0) {
                CHECK(M11_GameView_HandlePointerButton(
                          view, layout.new_game.x + layout.new_game.w / 2,
                          layout.new_game.y + layout.new_game.h / 2,
                          DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                          M11_GAME_INPUT_REDRAW,
                      "M12-selected DM2 New Game follows its source pointer path");
                if (dosPlatform) {
                    CHECK(!view->dm2State.startup_menu_active &&
                          view->dm2State.level_loaded &&
                          view->world.party.championCount > 0,
                          "M12-selected DM2 DOS New Game enters live runtime");
                } else {
                    CHECK(view->dm2State.startup_menu_active &&
                          !view->dm2State.level_loaded,
                          "M12-selected DM2 Mac New Game opens mirror selection");
                    CHECK(M11_GameView_HandlePointerButton(
                              view, 112, 130,
                              DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                              M11_GAME_INPUT_REDRAW &&
                          !view->dm2State.startup_menu_active &&
                          view->dm2State.level_loaded &&
                          view->world.party.championCount == 1,
                          "M12-selected DM2 Mac mirror enters live runtime");
                }
            }
        }
        if (view->dm2State.level_loaded) {
            DM2_V1_BootRuntimeReceipt runtime;
            memset(&runtime, 0, sizeof(runtime));
            CHECK(dm2_v1_boot_runtime_capture(profile, &runtime) &&
                  runtime.runtime_ready && runtime.current_level == 0,
                  "M12-selected DM2 platform owns the first authentic runtime");
            memset(framebuffer, 0, sizeof(framebuffer));
            M11_GameView_Draw(view, framebuffer, 320, 200);
            CHECK(view->dm2LastRuntimeFrameAccepted &&
                  view->dm2LastRuntimeRealAssetsReady &&
                  view->dm2LastRuntimeNoCoreFallbacks &&
                  view->dm2LastRuntimeFallbackDrawCount == 0,
                  "M12-selected DM2 first runtime frame uses original assets");
        }
    }
    M11_GameView_Shutdown(view);
    SDL_free(view);
}

typedef struct GameLeafScanReceipt {
    char searchRoot[FSP_PATH_MAX];
} GameLeafScanReceipt;

static void run_dm2_amiga_m12_handoff(M12_StartupMenuState* menu)
{
    const char* version_id = "amiga-en";
    int version_index = M12_AssetStatus_FindVersionIndex("dm2", version_id);
    const M12_AssetVersionStatus* version = version_index < 0 ? NULL :
        M12_AssetStatus_GetVersion(&menu->assetStatus, "dm2",
                                   (size_t)version_index);
    M12_LaunchIntent intent;
    M11_GameViewState* view;
    DM2_V1_BootProfile* profile;
    int tick;

    if (!version || !version->matched) {
        fprintf(stderr,
                "FAIL: selected root lacks authenticated dm2 %s media\n",
                version_id);
        ++failures;
        return;
    }

    /* Exercise the same explicit edition choice made in M12's platform and
     * version picker. AUTO prefers FM Towns when a mixed collection is
     * installed, so this route must carry the Amiga identity to M11. */
    menu->selectedIndex = 2;
    menu->activatedIndex = 2;
    menu->launchRequested = 1;
    menu->settings.graphicsIndex = M12_PRESENTATION_V1_ORIGINAL;
    menu->gameOptions[2].presentationModeIndex = M12_PRESENTATION_V1_ORIGINAL;
    menu->gameOptions[2].versionIndex = version_index;
    menu->gameOptions[2].architectureIndex = M12_ARCH_AMIGA;
    intent = M12_StartupMenu_GetLaunchIntent(menu);
    CHECK(intent.valid && intent.gameId && intent.versionId &&
          strcmp(intent.gameId, "dm2") == 0 &&
          strcmp(intent.versionId, version_id) == 0 &&
          intent.options.architectureIndex == M12_ARCH_AMIGA,
          "M12 explicit DM2 Amiga selection produces an authenticated launch intent");
    if (failures) return;

    view = (M11_GameViewState*)SDL_calloc(1, sizeof(*view));
    CHECK(view != NULL, "allocate DM2 Amiga game view");
    if (!view) return;
    M11_GameView_Init(view);
    CHECK(M11_GameView_OpenSelectedMenuEntry(view, menu) == 1,
          "DM2 Amiga opens through the M12-selected M11 handoff");
    profile = (DM2_V1_BootProfile*)view->dm2BootProfile;
    CHECK(view->active && view->startedFromLauncher && profile &&
          profile->platform == DM2_PLATFORM_AMIGA_EN &&
          view->dm2FmtownsSwooshActive &&
          view->dm2FmtownsTitleFrameReceipt.valid,
          "M12 DM2 Amiga launch binds its original SWSH/TITL profile");
    if (view->active && profile && profile->platform == DM2_PLATFORM_AMIGA_EN) {
        for (tick = 0; tick < 10000 && view->dm2FmtownsSwooshActive; ++tick) {
            (void)M11_GameView_AdvanceIdleTick(view);
        }
        CHECK(!view->dm2FmtownsSwooshActive &&
              view->dm2FmtownsFrameCount == 225u,
              "M12 DM2 Amiga completes the original SWSH transition");
        for (tick = 0; tick < 20000 && !view->dm2FmtownsTitleFinished; ++tick) {
            (void)M11_GameView_AdvanceIdleTick(view);
        }
        CHECK(view->dm2FmtownsTitleFinished &&
              view->dm2State.startup_menu_active &&
              !view->dm2State.level_loaded,
              "M12 DM2 Amiga title reaches its original New Game menu");
        {
            DM2_V1_StartupMenuPointerLayout layout = {0};
            CHECK(dm2_v1_boot_startup_menu_pointer_layout(
                      profile, &layout) && layout.valid &&
                  layout.new_game.w > 0 && layout.new_game.h > 0,
                  "M12 DM2 Amiga menu exposes its original New Game target");
            if (layout.valid && layout.new_game.w > 0 &&
                layout.new_game.h > 0) {
                CHECK(M11_GameView_HandlePointer(
                          view, layout.new_game.x + layout.new_game.w / 2,
                          layout.new_game.y + layout.new_game.h / 2, 1) ==
                          M11_GAME_INPUT_REDRAW &&
                      !view->dm2State.startup_menu_active &&
                      view->dm2State.level_loaded &&
                      view->world.party.championCount > 0,
                      "M12 DM2 Amiga New Game enters its original runtime");
            }
        }
    }
    M11_GameView_Shutdown(view);
    SDL_free(view);
}

static void run_dm2_fmtowns_m12_handoff(M12_StartupMenuState* menu)
{
    const char* version_id = "fmtowns-ja";
    int version_index = M12_AssetStatus_FindVersionIndex("dm2", version_id);
    const M12_AssetVersionStatus* version = version_index < 0 ? NULL :
        M12_AssetStatus_GetVersion(&menu->assetStatus, "dm2",
                                   (size_t)version_index);
    M12_LaunchIntent intent;
    M11_GameViewState* view;
    DM2_V1_BootProfile* profile;
    int tick;

    if (!version || !version->matched) {
        fprintf(stderr,
                "FAIL: selected root lacks authenticated dm2 %s media\n",
                version_id);
        ++failures;
        return;
    }
    menu->selectedIndex = 2;
    menu->activatedIndex = 2;
    menu->launchRequested = 1;
    menu->settings.graphicsIndex = M12_PRESENTATION_V1_ORIGINAL;
    menu->gameOptions[2].presentationModeIndex = M12_PRESENTATION_V1_ORIGINAL;
    menu->gameOptions[2].versionIndex = version_index;
    menu->gameOptions[2].architectureIndex = M12_ARCH_FM_TOWNS;
    intent = M12_StartupMenu_GetLaunchIntent(menu);
    CHECK(intent.valid && intent.gameId && intent.versionId &&
          strcmp(intent.gameId, "dm2") == 0 &&
          strcmp(intent.versionId, version_id) == 0 &&
          intent.options.architectureIndex == M12_ARCH_FM_TOWNS,
          "M12 explicit DM2 FM Towns selection produces an authenticated intent");
    if (failures) return;

    view = (M11_GameViewState*)SDL_calloc(1, sizeof(*view));
    CHECK(view != NULL, "allocate DM2 FM Towns game view");
    if (!view) return;
    M11_GameView_Init(view);
    CHECK(M11_GameView_OpenSelectedMenuEntry(view, menu) == 1,
          "DM2 FM Towns opens through the M12-selected M11 handoff");
    profile = (DM2_V1_BootProfile*)view->dm2BootProfile;
    CHECK(view->active && view->startedFromLauncher && profile &&
          profile->platform == DM2_PLATFORM_FMTOWNS_JA &&
          view->dm2FmtownsSwooshActive,
          "M12 DM2 FM Towns launch binds its original SWSH/TITL profile");
    if (view->active && profile &&
        profile->platform == DM2_PLATFORM_FMTOWNS_JA) {
        for (tick = 0; tick < 20000 && view->dm2FmtownsSwooshActive; ++tick)
            (void)M11_GameView_AdvanceIdleTick(view);
        for (tick = 0; tick < 20000 && !view->dm2FmtownsTitleFinished; ++tick)
            (void)M11_GameView_AdvanceIdleTick(view);
        CHECK(view->dm2FmtownsTitleFinished &&
              view->dm2State.startup_menu_active &&
              !view->dm2State.level_loaded,
              "M12-selected FM Towns title reaches its source New Game menu");
        if (view->dm2FmtownsTitleFinished &&
            view->dm2State.startup_menu_active) {
            DM2_V1_StartupMenuPointerLayout layout = {0};
            CHECK(dm2_v1_boot_startup_menu_pointer_layout(profile, &layout) &&
                  layout.valid && layout.new_game.w > 0 &&
                  layout.new_game.h > 0,
                  "M12-selected FM Towns menu exposes its original New Game target");
            if (layout.valid && layout.new_game.w > 0 &&
                layout.new_game.h > 0) {
                CHECK(M11_GameView_HandlePointerButton(
                          view, layout.new_game.x + layout.new_game.w / 2,
                          layout.new_game.y + layout.new_game.h / 2,
                          DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                          M11_GAME_INPUT_REDRAW &&
                      view->dm2State.startup_menu_active &&
                      !view->dm2State.level_loaded,
                      "FM Towns New Game opens the source champion selector");
                CHECK(M11_GameView_HandlePointerButton(
                          view, 100, 60,
                          DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                          M11_GAME_INPUT_REDRAW &&
                      !view->dm2State.startup_menu_active &&
                      view->dm2State.level_loaded &&
                      view->world.party.championCount == 1,
                      "M12-selected FM Towns mirror enters live runtime");
            }
        }
        if (view->dm2State.level_loaded) {
            unsigned char framebuffer[320u * 200u];
            DM2_V1_BootRuntimeReceipt runtime;
            memset(&runtime, 0, sizeof(runtime));
            CHECK(dm2_v1_boot_runtime_capture(profile, &runtime) &&
                  runtime.runtime_ready && runtime.current_level == 0,
                  "M12-selected FM Towns owns the first authentic runtime");
            memset(framebuffer, 0, sizeof(framebuffer));
            M11_GameView_Draw(view, framebuffer, 320, 200);
            CHECK(view->dm2LastRuntimeFrameAccepted &&
                  view->dm2LastRuntimeRealAssetsReady &&
                  view->dm2LastRuntimeNoCoreFallbacks &&
                  view->dm2LastRuntimeFallbackDrawCount == 0,
                  "M12-selected FM Towns first frame uses original assets");
        }
    }
    M11_GameView_Shutdown(view);
    SDL_free(view);
}

static int record_game_leaf_search_root(const M12_AssetScanProgress* progress,
                                        void* userData)
{
    GameLeafScanReceipt* receipt = (GameLeafScanReceipt*)userData;
    if (progress && receipt &&
        strcmp(progress->currentTask, "search root") == 0) {
        snprintf(receipt->searchRoot, sizeof(receipt->searchRoot), "%s",
                 progress->currentPath);
    }
    return 1;
}

/** Verify persisted-root M12 selection hands authenticated DM1, CSB, and DM2
 * editions to their native runtime owners.
 */
int main(void)
{
    static const char* const games[] = {"dm1", "csb", "dm2"};
    static const char* const versions[] = {"pc34-en", "fmtowns-en", "pc-en"};
    static const char* const autoVersions[] = {"fmtowns-en", "fmtowns-en", "fmtowns-ja"};
    static const char* const staleVersions[] = {"pc34-en", "fmtowns-ja", "pc-en"};
    static const char* const alternateVersions[] = {
        "amiga20-en", "fmtowns-ja", "mac-en-retail"
    };
    static const M12_Architecture alternateArchitectures[] = {
        M12_ARCH_AMIGA, M12_ARCH_FM_TOWNS, M12_ARCH_MAC
    };
    static const M11_GameSourceKind kinds[] = {
        M11_GAME_SOURCE_BUILTIN_CATALOG, M11_GAME_SOURCE_CSB_BOOT,
        M11_GAME_SOURCE_DM2_BOOT
    };
    const char* root = getenv("FIRESTAFF_M12_ORIGINAL_MENU_ROOT");
    const char* scratch = getenv("TMPDIR");
    char physical[FSP_PATH_MAX], configPath[FSP_PATH_MAX];
    M12_StartupMenuState* menu;
    M12_StartupMenuInitOptions options;
    M12_Config config;
    int game;

    if (!root || !root[0]) {
        puts("SKIP: FIRESTAFF_M12_ORIGINAL_MENU_ROOT is required");
        return 77;
    }
    if (!scratch || !scratch[0] || !FSP_DirExists(root) ||
        !FSP_ResolvePhysicalPath(physical, sizeof(physical), root) ||
        !FSP_JoinPath(configPath, sizeof(configPath), scratch, "menu.toml") ||
        !FSP_CreateDirectoryRecursive(scratch)) {
        fputs("FAIL: original root or isolated scratch is unavailable\n", stderr);
        return 1;
    }
    CHECK(SDL_setenv_unsafe("FIRESTAFF_CONFIG_PATH", configPath, 1) == 0,
          "select isolated configuration");
    CHECK(SDL_Init(0), "initialize SDL");
    menu = (M12_StartupMenuState*)SDL_calloc(1, sizeof(*menu));
    CHECK(menu != NULL, "allocate menu");
    if (failures) goto cleanup;

    memset(&options, 0, sizeof(options));
    options.skipScreenshotGalleryScan = 1;
    options.scanAllGames = 1;
    M12_StartupMenu_InitWithOptions(menu, scratch, NULL, &options);
    CHECK(M12_StartupMenu_SetDataDirectory(menu, root),
          "select original collection through the menu");
    CHECK(strcmp(M12_StartupMenu_GetVisibleDataDir(menu), physical) == 0,
          "menu displays physical selected root");
    (void)M12_Config_Load(&config, NULL);
    CHECK(strcmp(config.dataDir, physical) == 0,
          "selected root is persisted");
    M12_StartupMenu_Destroy(menu);
    memset(menu, 0, sizeof(*menu));
    M12_StartupMenu_InitWithOptions(menu, NULL, NULL, &options);
    CHECK(strcmp(M12_StartupMenu_GetVisibleDataDir(menu), physical) == 0 &&
          strcmp(M12_AssetStatus_GetDataDir(&menu->assetStatus), physical) == 0,
          "reopened menu scans the persisted root");

    /* Catalogue indices are implementation details. Persist deliberately
     * stale indices alongside the intended stable IDs and require the menu
     * to restore each authenticated edition after scanning the collection. */
    CHECK(M12_Config_Load(&config, NULL),
          "load isolated config before stable edition-ID check");
    for (game = 0; game < 3; ++game) {
        int wanted = M12_AssetStatus_FindVersionIndex(games[game],
                                                      versions[game]);
        int architecture = game == 1 ? M12_ARCH_FM_TOWNS : M12_ARCH_PC;
        int stale = -1;
        size_t candidate;
        CHECK(wanted >= 0 && M12_AssetStatus_GetVersion(
                  &menu->assetStatus, games[game], (size_t)wanted)->matched,
              "stable edition-ID test target exists in original media");
        for (candidate = 0;
             candidate < M12_AssetStatus_GetVersionCount(games[game]);
             ++candidate) {
            if (candidate != (size_t)wanted &&
                M12_AssetStatus_GetVersionArchitecture(
                    games[game], (size_t)candidate) == architecture) {
                stale = candidate;
                break;
            }
        }
        CHECK(stale >= 0,
              "stable edition-ID test has a conflicting same-platform index");
        if (wanted >= 0 && stale >= 0) {
            config.gameArchitectureIndex[game] = architecture;
            config.gameVersionIndex[game] = stale;
            snprintf(config.gameVersionId[game],
                     sizeof(config.gameVersionId[game]), "%s",
                     versions[game]);
        }
    }
    CHECK(M12_Config_Save(&config),
          "save deliberately stale indices with stable edition IDs");
    M12_StartupMenu_Destroy(menu);
    memset(menu, 0, sizeof(*menu));
    M12_StartupMenu_InitWithOptions(menu, NULL, NULL, &options);
    for (game = 0; game < 3; ++game) {
        int wanted = M12_AssetStatus_FindVersionIndex(games[game],
                                                      versions[game]);
        CHECK(menu->gameOptions[game].versionIndex == wanted,
              "stable edition ID overrides a stale catalogue index");
    }

    /* The graphical launcher can defer its first expensive scan until its
     * loading screen is active. Exercise that path with the same conflicting
     * indices so both synchronous and deferred startup restore the edition. */
    CHECK(M12_Config_Load(&config, NULL),
          "load config before deferred stable edition-ID check");
    for (game = 0; game < 3; ++game) {
        int wanted = M12_AssetStatus_FindVersionIndex(games[game],
                                                      versions[game]);
        int architecture = game == 1 ? M12_ARCH_FM_TOWNS : M12_ARCH_PC;
        int stale = -1;
        size_t candidate;
        for (candidate = 0;
             candidate < M12_AssetStatus_GetVersionCount(games[game]);
             ++candidate) {
            if (candidate != (size_t)wanted &&
                M12_AssetStatus_GetVersionArchitecture(
                    games[game], (size_t)candidate) == architecture) {
                stale = (int)candidate;
                break;
            }
        }
        CHECK(wanted >= 0 && stale >= 0,
              "deferred stable-ID test has a same-platform stale index");
        if (wanted >= 0 && stale >= 0) {
            config.gameArchitectureIndex[game] = architecture;
            config.gameVersionIndex[game] = stale;
            snprintf(config.gameVersionId[game],
                     sizeof(config.gameVersionId[game]), "%s",
                     versions[game]);
        }
    }
    CHECK(M12_Config_Save(&config),
          "save stale indices before deferred scan");
    M12_StartupMenu_Destroy(menu);
    memset(menu, 0, sizeof(*menu));
    options.skipAssetScan = 1;
    M12_StartupMenu_InitWithOptions(menu, NULL, NULL, &options);
    CHECK(menu->deferredScanPending,
          "launcher startup defers its authentic-media scan");
    M12_StartupMenu_RunDeferredScan(menu, NULL, NULL);
    CHECK(!menu->deferredScanPending,
          "deferred original-media scan completes");
    for (game = 0; game < 3; ++game) {
        int wanted = M12_AssetStatus_FindVersionIndex(games[game],
                                                      versions[game]);
        CHECK(menu->gameOptions[game].versionIndex == wanted,
              "deferred scan restores the stable edition ID");
    }

    /* Direct --game scanning narrows a collection to that game's leaf, while
     * the visible menu above continues to own the entire persisted root. */
    for (game = 0; game < 3 && !failures; ++game) {
        M12_AssetStatus* scoped = (M12_AssetStatus*)SDL_calloc(1, sizeof(*scoped));
        M12_AssetStatusScanOptions scanOptions = {0};
        GameLeafScanReceipt receipt = {{0}};
        char expectedLeaf[FSP_PATH_MAX];
        int versionIndex = M12_AssetStatus_FindVersionIndex(
            games[game], autoVersions[game]);
        const M12_AssetVersionStatus* selectedVersion = NULL;
        CHECK(scoped != NULL &&
              FSP_JoinPath(expectedLeaf, sizeof(expectedLeaf), physical,
                           games[game]),
              "allocate original-media game-leaf scan");
        if (failures) {
            SDL_free(scoped);
            break;
        }
        scanOptions.progressFn = record_game_leaf_search_root;
        scanOptions.progressUserData = &receipt;
        M12_AssetStatus_ScanGameWithOptions(scoped, physical, games[game],
                                            &scanOptions);
        CHECK(strcmp(receipt.searchRoot, expectedLeaf) == 0,
              "direct game scan visits only its collection leaf");
        CHECK(strcmp(M12_AssetStatus_GetDataDir(scoped), physical) == 0,
              "direct game scan retains the persisted collection root");
        if (versionIndex >= 0) {
            selectedVersion = M12_AssetStatus_GetVersion(
                scoped, games[game], (size_t)versionIndex);
        }
        CHECK(selectedVersion && selectedVersion->matched,
              "direct game leaf retains the authenticated AUTO edition");
        SDL_free(scoped);
    }

    /* Preserve the explicit PC/FM Towns/DOS handoff coverage. */
    for (game = 0; game < 3 && !failures; ++game) {
        M12_LaunchIntent intent;
        M11_GameViewState* view;
        const M12_AssetVersionStatus* version;
        int versionIndex = M12_AssetStatus_FindVersionIndex(games[game], versions[game]);
        version = versionIndex < 0 ? NULL : M12_AssetStatus_GetVersion(
            &menu->assetStatus, games[game], (size_t)versionIndex);
        if (!version || !version->matched) {
            fprintf(stderr, "FAIL: selected root lacks authenticated %s %s media\n",
                    games[game], versions[game]);
            ++failures;
            break;
        }
        menu->selectedIndex = game;
        menu->activatedIndex = game;
        menu->launchRequested = 1;
        menu->settings.graphicsIndex = M12_PRESENTATION_V1_ORIGINAL;
        menu->gameOptions[game].presentationModeIndex = M12_PRESENTATION_V1_ORIGINAL;
        menu->gameOptions[game].versionIndex = versionIndex;
        if (game == 1) menu->gameOptions[game].architectureIndex = M12_ARCH_FM_TOWNS;
        if (game == 2) menu->gameOptions[game].architectureIndex = M12_ARCH_PC;
        intent = M12_StartupMenu_GetLaunchIntent(menu);
        CHECK(intent.valid && intent.gameId &&
              strcmp(intent.gameId, games[game]) == 0,
              "selected original game produces a valid launch intent");
        if (failures) break;
        view = (M11_GameViewState*)SDL_calloc(1, sizeof(*view));
        CHECK(view != NULL, "allocate game view");
        if (!view) break;
        M11_GameView_Init(view);
        CHECK(M11_GameView_OpenSelectedMenuEntry(view, menu) == 1,
              "selected menu entry opens original runtime");
        CHECK(view->active && view->startedFromLauncher &&
              view->sourceKind == kinds[game] &&
              strcmp(view->sourceId, games[game]) == 0,
              "launch reaches the game's source-owned M11 state");
        if (game == 1) CHECK(view->csbBootProfile != NULL,
                             "CSB owns a boot profile");
        if (game == 2) CHECK(view->dm2BootProfile != NULL,
                             "DM2 owns a boot profile");
        M11_GameView_Shutdown(view);
        SDL_free(view);
    }

    /* Reopening the collection must preserve explicit non-default platform
     * choices as well as the common PC/Towns routes above. These editions
     * are present in the authenticated local collection and exercise three
     * independent native media owners. */
    for (game = 0; game < 3 && !failures; ++game) {
        M12_LaunchIntent intent;
        M11_GameViewState* view;
        const M12_AssetVersionStatus* version;
        int versionIndex = M12_AssetStatus_FindVersionIndex(
            games[game], alternateVersions[game]);
        version = versionIndex < 0 ? NULL : M12_AssetStatus_GetVersion(
            &menu->assetStatus, games[game], (size_t)versionIndex);
        if (!version || !version->matched) {
            fprintf(stderr, "FAIL: selected root lacks authenticated %s %s media\n",
                    games[game], alternateVersions[game]);
            ++failures;
            break;
        }
        menu->selectedIndex = game;
        menu->activatedIndex = game;
        menu->launchRequested = 1;
        menu->settings.graphicsIndex = M12_PRESENTATION_V1_ORIGINAL;
        menu->gameOptions[game].presentationModeIndex =
            M12_PRESENTATION_V1_ORIGINAL;
        menu->gameOptions[game].versionIndex = versionIndex;
        menu->gameOptions[game].architectureIndex = alternateArchitectures[game];
        intent = M12_StartupMenu_GetLaunchIntent(menu);
        CHECK(intent.valid && intent.versionId &&
              strcmp(intent.gameId, games[game]) == 0 &&
              strcmp(intent.versionId, alternateVersions[game]) == 0 &&
              intent.options.architectureIndex == (int)alternateArchitectures[game],
              "explicit alternate platform survives the reopened collection root");
        if (failures) break;
        view = (M11_GameViewState*)SDL_calloc(1, sizeof(*view));
        CHECK(view != NULL, "allocate alternate-platform game view");
        if (!view) break;
        M11_GameView_Init(view);
        CHECK(M11_GameView_OpenSelectedMenuEntry(view, menu) == 1,
              "alternate platform opens through the M12-selected runtime handoff");
        CHECK(view->active && view->startedFromLauncher &&
              view->sourceKind == kinds[game] &&
              strcmp(view->sourceId, games[game]) == 0,
              "alternate platform reaches its source-owned M11 state");
        if (game == 0) {
            CHECK(view->assetLoader.legacyDm1 &&
                  view->assetLoader.legacyBigEndian,
                  "DM1 handoff owns the selected Amiga media loader");
        } else if (game == 1) {
            const CSB_V1_BootProfile* profile =
                (const CSB_V1_BootProfile*)view->csbBootProfile;
            CHECK(profile &&
                  profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA,
                  "CSB handoff owns the selected FM Towns Japanese profile");
        } else {
            const DM2_V1_BootProfile* profile =
                (const DM2_V1_BootProfile*)view->dm2BootProfile;
            CHECK(profile && profile->platform == DM2_PLATFORM_MAC_EN,
                  "DM2 handoff owns the selected Macintosh retail profile");
        }
        M11_GameView_Shutdown(view);
        SDL_free(view);
    }

    /* The persisted collection route must retain CSB's authenticated A31M
     * edition too. The selected original ZIP contains a multilingual A31M
     * disk, despite its historical `_Amiga_EN` filename; assert the edition
     * identified from its original GRAPHICS.DAT and program hashes. The
     * standalone A31E test covers the distinct English-only release. */
    if (!failures) {
        const char* versionId = "amiga31-multi";
        int versionIndex = M12_AssetStatus_FindVersionIndex("csb", versionId);
        const M12_AssetVersionStatus* version = versionIndex < 0 ? NULL :
            M12_AssetStatus_GetVersion(&menu->assetStatus, "csb",
                                       (size_t)versionIndex);
        M12_LaunchIntent intent;
        M11_GameViewState* view;
        const CSB_V1_BootProfile* profile;

        if (!version || !version->matched) {
            fprintf(stderr,
                    "FAIL: selected root lacks authenticated csb %s media\n",
                    versionId);
            ++failures;
        } else {
            menu->selectedIndex = 1;
            menu->activatedIndex = 1;
            menu->launchRequested = 1;
            menu->settings.graphicsIndex = M12_PRESENTATION_V1_ORIGINAL;
            menu->gameOptions[1].presentationModeIndex =
                M12_PRESENTATION_V1_ORIGINAL;
            menu->gameOptions[1].versionIndex = versionIndex;
            menu->gameOptions[1].architectureIndex = M12_ARCH_AMIGA;
            intent = M12_StartupMenu_GetLaunchIntent(menu);
            CHECK(intent.valid && intent.gameId && intent.versionId &&
                  strcmp(intent.gameId, "csb") == 0 &&
                  strcmp(intent.versionId, versionId) == 0 &&
                  intent.options.architectureIndex == M12_ARCH_AMIGA,
                  "persisted collection root preserves explicit CSB Amiga 3.1 multilingual");
            view = (M11_GameViewState*)SDL_calloc(1, sizeof(*view));
            CHECK(view != NULL, "allocate CSB Amiga game view");
            if (view) {
                M11_GameView_Init(view);
                CHECK(M11_GameView_OpenSelectedMenuEntry(view, menu) == 1,
                      "CSB Amiga opens through persisted-root M12 handoff");
                profile = (const CSB_V1_BootProfile*)view->csbBootProfile;
                CHECK(view->active && view->startedFromLauncher &&
                      view->sourceKind == kinds[1] &&
                      strcmp(view->sourceId, "csb") == 0 && profile &&
                      profile->variant_id == CSB_V1_VARIANT_AMIGA31_MULTI,
                      "CSB Amiga handoff retains its native A31M boot profile");
                M11_GameView_Shutdown(view);
                SDL_free(view);
            }
        }
    }

    if (!failures) run_dm2_amiga_m12_handoff(menu);
    if (!failures) run_dm2_fmtowns_m12_handoff(menu);
    if (!failures) run_dm2_m12_dos_or_mac_handoff(
        menu, "pc-en", M12_ARCH_PC, DM2_PLATFORM_PC_EN);
    if (!failures) run_dm2_m12_dos_or_mac_handoff(
        menu, "mac-en-retail", M12_ARCH_MAC, DM2_PLATFORM_MAC_EN);

    /* The authentic v1.2 preservation ZIP contains an inner ZIP, with the
     * STX disk under "Floppy Disks STX/". Reopening the collection root must
     * discover that nested path and preserve the Atari source through the
     * normal M12 -> M11 handoff. */
    if (!failures) {
        const char* versionId = "st12-en";
        int versionIndex = M12_AssetStatus_FindVersionIndex("dm1", versionId);
        const M12_AssetVersionStatus* version = versionIndex < 0 ? NULL :
            M12_AssetStatus_GetVersion(&menu->assetStatus, "dm1",
                                       (size_t)versionIndex);
        M12_LaunchIntent intent;
        M11_GameViewState* view;
        if (!version || !version->matched) {
            fprintf(stderr,
                    "FAIL: selected root lacks authenticated dm1 %s media\n",
                    versionId);
            ++failures;
        } else {
            menu->selectedIndex = 0;
            menu->activatedIndex = 0;
            menu->launchRequested = 1;
            menu->settings.graphicsIndex = M12_PRESENTATION_V1_ORIGINAL;
            menu->gameOptions[0].presentationModeIndex =
                M12_PRESENTATION_V1_ORIGINAL;
            menu->gameOptions[0].versionIndex = versionIndex;
            menu->gameOptions[0].architectureIndex = M12_ARCH_ATARI_ST;
            intent = M12_StartupMenu_GetLaunchIntent(menu);
            CHECK(intent.valid && intent.versionId &&
                  strcmp(intent.gameId, "dm1") == 0 &&
                  strcmp(intent.versionId, versionId) == 0 &&
                  intent.options.architectureIndex == M12_ARCH_ATARI_ST,
                  "persisted collection root preserves explicit DM1 Atari ST 1.2");
            view = (M11_GameViewState*)SDL_calloc(1, sizeof(*view));
            CHECK(view != NULL, "allocate DM1 Atari ST 1.2 game view");
            if (view) {
                M11_GameView_Init(view);
                CHECK(M11_GameView_OpenSelectedMenuEntry(view, menu) == 1,
                      "DM1 Atari ST 1.2 opens through persisted-root M12 handoff");
                CHECK(view->active && view->startedFromLauncher &&
                      view->sourceKind == kinds[0] &&
                      strcmp(view->sourceId, "dm1") == 0 &&
                      view->assetLoader.atariStDm1,
                      "DM1 Atari ST 1.2 reaches its native M11 media owner");
                M11_GameView_Shutdown(view);
                SDL_free(view);
            }
        }
    }

    /* AUTO must override a stale matched row after reopening the collection.
     * The CSB disc supplies both language editions, so JPN is a real stale
     * row rather than a fallback to the expected English edition. */
    for (game = 0; game < 3 && !failures; ++game) {
        M12_LaunchIntent intent;
        M11_GameViewState* view;
        const M12_AssetVersionStatus* version;
        int versionIndex = M12_AssetStatus_FindVersionIndex(games[game], autoVersions[game]);
        int staleVersionIndex = M12_AssetStatus_FindVersionIndex(
            games[game], staleVersions[game]);
        version = versionIndex < 0 ? NULL : M12_AssetStatus_GetVersion(
            &menu->assetStatus, games[game], (size_t)versionIndex);
        if (!version || !version->matched) {
            fprintf(stderr, "FAIL: selected root lacks authenticated %s %s media\n",
                    games[game], autoVersions[game]);
            ++failures;
            break;
        }
        if (staleVersionIndex < 0 ||
            !M12_AssetStatus_GetVersion(&menu->assetStatus, games[game],
                                        (size_t)staleVersionIndex)->matched) {
            fprintf(stderr, "FAIL: selected root lacks stale %s %s media\n",
                    games[game], staleVersions[game]);
            ++failures;
            break;
        }
        menu->selectedIndex = game;
        menu->activatedIndex = game;
        menu->launchRequested = 1;
        menu->settings.graphicsIndex = M12_PRESENTATION_V1_ORIGINAL;
        menu->gameOptions[game].presentationModeIndex = M12_PRESENTATION_V1_ORIGINAL;
        menu->gameOptions[game].versionIndex = staleVersionIndex;
        menu->gameOptions[game].architectureIndex = M12_ARCH_AUTO;
        intent = M12_StartupMenu_GetLaunchIntent(menu);
        CHECK(intent.valid && intent.gameId &&
              strcmp(intent.gameId, games[game]) == 0,
              "selected original game produces a valid launch intent");
        CHECK(intent.versionId &&
              strcmp(intent.versionId, autoVersions[game]) == 0 &&
              intent.options.versionIndex == versionIndex &&
              intent.options.architectureIndex == M12_ARCH_AUTO,
              "AUTO resolves the authenticated FM Towns edition despite a stale version row");
        if (failures) break;
        view = (M11_GameViewState*)SDL_calloc(1, sizeof(*view));
        CHECK(view != NULL, "allocate game view");
        if (!view) break;
        M11_GameView_Init(view);
        CHECK(M11_GameView_OpenSelectedMenuEntry(view, menu) == 1,
              "selected menu entry opens original runtime");
        CHECK(view->active && view->startedFromLauncher &&
              view->sourceKind == kinds[game] &&
              strcmp(view->sourceId, games[game]) == 0,
              "launch reaches the game's source-owned M11 state");
        if (game == 0) CHECK(view->dm1FmtownsStartupReceiptValid,
                             "DM1 M11 handoff owns FM Towns startup");
        if (game == 1) {
            const CSB_V1_BootProfile* profile =
                (const CSB_V1_BootProfile*)view->csbBootProfile;
            CHECK(profile && profile->variant_id == CSB_V1_VARIANT_FMTOWNS_EN &&
                  profile->fmtowns_executable_size > 0u &&
                  profile->fmtowns_graphics_size > 0u,
                  "CSB M11 handoff owns the verified FM Towns program and graphics");
        }
        if (game == 2) {
            const DM2_V1_BootProfile* profile =
                (const DM2_V1_BootProfile*)view->dm2BootProfile;
            DM2_V1_StartupMenuPointerLayout layout = {0};
            int tick;
            CHECK(profile && profile->platform == DM2_PLATFORM_FMTOWNS_JA &&
                  profile->fmtowns_disc_image_size > 0u,
                  "DM2 M11 handoff owns the authenticated FM Towns disc");
            /* Keep the persisted M12 selection as the owner through the
             * complete source title and the first retail GAME_LOAD action.
             * The direct-M11 original-media test covers this sequence too,
             * but cannot detect a broken M12-selected runtime handoff. */
            for (tick = 0; tick < 20000 && view->dm2FmtownsSwooshActive;
                 ++tick) {
                (void)M11_GameView_AdvanceIdleTick(view);
            }
            for (tick = 0; tick < 20000 &&
                           !view->dm2FmtownsTitleFinished; ++tick) {
                (void)M11_GameView_AdvanceIdleTick(view);
            }
            CHECK(view->dm2FmtownsTitleFinished &&
                  view->dm2State.startup_menu_active &&
                  !view->dm2State.level_loaded,
                  "M12-selected FM Towns title reaches its source New Game menu");
            if (view->dm2FmtownsTitleFinished &&
                view->dm2State.startup_menu_active) {
                CHECK(profile &&
                      dm2_v1_boot_startup_menu_pointer_layout(
                          (DM2_V1_BootProfile*)view->dm2BootProfile,
                          &layout) && layout.valid &&
                      layout.new_game.w > 0 && layout.new_game.h > 0,
                      "M12-selected FM Towns menu owns its original New Game target");
                if (layout.valid && layout.new_game.w > 0 &&
                    layout.new_game.h > 0) {
                    CHECK(M11_GameView_HandlePointerButton(
                              view,
                              layout.new_game.x + layout.new_game.w / 2,
                              layout.new_game.y + layout.new_game.h / 2,
                              DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                              M11_GAME_INPUT_REDRAW,
                          "M12-selected FM Towns New Game enters source preselection");
                    CHECK(view->dm2State.startup_menu_active &&
                          !view->dm2State.level_loaded,
                          "FM Towns keeps preselection separate from GAME_LOAD");
                    CHECK(M11_GameView_HandlePointerButton(
                              view, 100, 60,
                              DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                              M11_GAME_INPUT_REDRAW,
                          "M12-selected FM Towns mirror commits the first champion");
                    CHECK(!view->dm2State.startup_menu_active &&
                          view->dm2State.level_loaded &&
                          view->world.party.championCount == 1,
                          "M12-selected FM Towns New Game reaches live dungeon state");
                }
            }
        }
        M11_GameView_Shutdown(view);
        SDL_free(view);
    }

    /* Changing the selected collection can make a persisted edition ID
     * unavailable while another authentic edition for the same platform is
     * present. Recover to that original and persist its stable ID. */
    if (!failures) {
        char alternateRoot[FSP_PATH_MAX] = {0};
        char alternateDm1Dir[FSP_PATH_MAX] = {0};
        char alternateCsbDir[FSP_PATH_MAX] = {0};
        char alternateDm2Dir[FSP_PATH_MAX] = {0};
        char alternateArchive[FSP_PATH_MAX] = {0};
        char alternateCsbArchive[FSP_PATH_MAX] = {0};
        char alternateDm2Archive[FSP_PATH_MAX] = {0};
        char originalArchive[FSP_PATH_MAX] = {0};
        char originalCsbArchive[FSP_PATH_MAX] = {0};
        char originalDm2Archive[FSP_PATH_MAX] = {0};
        char originalEnglishArchive[FSP_PATH_MAX] = {0};
        char alternateSwoosh[FSP_PATH_MAX] = {0};
        int oldVersion = M12_AssetStatus_FindVersionIndex("dm1", "pc34-en");
        int oldCsbVersion = M12_AssetStatus_FindVersionIndex("csb", "amiga31-en");
        int oldDm2Version = M12_AssetStatus_FindVersionIndex("dm2", "pc-en");
        int alternateVersion = M12_AssetStatus_FindVersionIndex(
            "dm1", "pc34-multi");
        const M12_AssetVersionStatus* oldDm1 = oldVersion < 0 ? NULL :
            M12_AssetStatus_GetVersion(&menu->assetStatus, "dm1",
                                       (size_t)oldVersion);
        const M12_AssetVersionStatus* oldCsb = oldCsbVersion < 0 ? NULL :
            M12_AssetStatus_GetVersion(&menu->assetStatus, "csb",
                                       (size_t)oldCsbVersion);
        const M12_AssetVersionStatus* oldDm2 = oldDm2Version < 0 ? NULL :
            M12_AssetStatus_GetVersion(&menu->assetStatus, "dm2",
                                       (size_t)oldDm2Version);

        CHECK(FSP_JoinPath(alternateRoot, sizeof(alternateRoot), scratch,
                           "selected-edition-fallback") &&
              FSP_JoinPath(alternateDm1Dir, sizeof(alternateDm1Dir),
                           alternateRoot, "dm1") &&
              FSP_JoinPath(alternateCsbDir, sizeof(alternateCsbDir),
                           alternateRoot, "csb") &&
              FSP_JoinPath(alternateDm2Dir, sizeof(alternateDm2Dir),
                           alternateRoot, "dm2") &&
              FSP_JoinPath(originalArchive, sizeof(originalArchive), root,
                           "dm1/Dungeon-Master_DOS_FR_EUDATA.zip") &&
              FSP_JoinPath(originalCsbArchive, sizeof(originalCsbArchive), root,
                           "csb/Dungeon-Master-Chaos-Strikes-Back---Expansion-Set-1_Amiga_EN.zip") &&
              FSP_JoinPath(originalDm2Archive,
                           sizeof(originalDm2Archive), root,
                           "dm2/Dungeon-Master-II-Skullkeep_DOS_FR.zip") &&
              FSP_JoinPath(originalEnglishArchive,
                           sizeof(originalEnglishArchive), root,
                           "dm1/Dungeon-Master_DOS_EN_Version-34.zip") &&
              FSP_JoinPath(alternateArchive, sizeof(alternateArchive),
                           alternateDm1Dir,
                           "Dungeon-Master_DOS_FR_EUDATA.zip") &&
              FSP_JoinPath(alternateCsbArchive, sizeof(alternateCsbArchive),
                           alternateCsbDir,
                           "Dungeon-Master-Chaos-Strikes-Back---Expansion-Set-1_Amiga_EN.zip") &&
              FSP_JoinPath(alternateDm2Archive,
                           sizeof(alternateDm2Archive), alternateDm2Dir,
                           "Dungeon-Master-II-Skullkeep_DOS_FR.zip") &&
              FSP_JoinPath(alternateSwoosh, sizeof(alternateSwoosh),
                           alternateDm1Dir, "SWOOSH") &&
              oldDm1 && oldDm1->matched && oldCsb && oldCsb->matched &&
              oldDm2 && oldDm2->matched && alternateVersion >= 0,
              "prepare fallback between authenticated DM1, CSB, and DM2 editions");
        if (!failures) {
            M12_Config fallbackConfig;
            CHECK(FSP_CreateDirectoryRecursive(alternateDm1Dir) &&
                  FSP_CreateDirectoryRecursive(alternateCsbDir) &&
                  FSP_CreateDirectoryRecursive(alternateDm2Dir) &&
                  copy_original_archive(originalArchive, alternateArchive) &&
                  copy_original_archive(originalCsbArchive,
                                        alternateCsbArchive) &&
                  copy_original_archive(originalDm2Archive,
                                        alternateDm2Archive),
                  "stage unchanged DM1, CSB, and DM2 editions in an isolated root");
            {
                char virtualSwoosh[FSP_PATH_MAX * 2];
                CHECK(snprintf(virtualSwoosh, sizeof(virtualSwoosh),
                               "%s::SWOOSH", originalEnglishArchive) > 0 &&
                      asset_extract_virtual_path(virtualSwoosh,
                                                 alternateSwoosh),
                      "stage the unchanged authentic PC 3.4 startup logo needed by French data");
            }
            CHECK(M12_Config_Load(&fallbackConfig, NULL),
                  "load config before changing the selected media root");
            fallbackConfig.gameArchitectureIndex[0] = M12_ARCH_PC;
            fallbackConfig.gameVersionIndex[0] = oldVersion;
            snprintf(fallbackConfig.gameVersionId[0],
                     sizeof(fallbackConfig.gameVersionId[0]), "%s", "pc34-en");
            fallbackConfig.gameArchitectureIndex[1] = M12_ARCH_AMIGA;
            fallbackConfig.gameVersionIndex[1] = oldCsbVersion;
            snprintf(fallbackConfig.gameVersionId[1],
                     sizeof(fallbackConfig.gameVersionId[1]), "%s", "amiga31-en");
            fallbackConfig.gameArchitectureIndex[2] = M12_ARCH_PC;
            fallbackConfig.gameVersionIndex[2] = oldDm2Version;
            snprintf(fallbackConfig.gameVersionId[2],
                     sizeof(fallbackConfig.gameVersionId[2]), "%s", "pc-en");
            CHECK(M12_Config_Save(&fallbackConfig),
                  "persist DM1, CSB, and DM2 editions before changing roots");
            menu->gameOptions[0].architectureIndex = M12_ARCH_PC;
            menu->gameOptions[0].versionIndex = oldVersion;
            menu->gameOptions[1].architectureIndex = M12_ARCH_AMIGA;
            menu->gameOptions[1].versionIndex = oldCsbVersion;
            menu->gameOptions[2].architectureIndex = M12_ARCH_PC;
            menu->gameOptions[2].versionIndex = oldDm2Version;
            CHECK(M12_StartupMenu_SetDataDirectory(menu, alternateRoot),
                  "scan the alternate root containing authentic fallback media for all three games");
            alternateVersion = M12_AssetStatus_FindVersionIndex("dm1",
                                                                 "pc34-multi");
            {
                const M12_AssetVersionStatus* matched = alternateVersion < 0 ? NULL :
                M12_AssetStatus_GetVersion(&menu->assetStatus, "dm1",
                                           (size_t)alternateVersion);
                if (!matched || !matched->matched ||
                    menu->gameOptions[0].architectureIndex != M12_ARCH_PC ||
                    menu->gameOptions[0].versionIndex != alternateVersion) {
                    fprintf(stderr,
                            "fallback detail: found=%d matched=%d requested=%d actual=%d architecture=%d dataDir=%s\n",
                            alternateVersion, matched ? matched->matched : 0,
                            alternateVersion, menu->gameOptions[0].versionIndex,
                            menu->gameOptions[0].architectureIndex,
                            M12_AssetStatus_GetDataDir(&menu->assetStatus));
                }
                CHECK(matched && matched->matched &&
                      menu->gameOptions[0].architectureIndex == M12_ARCH_PC &&
                      menu->gameOptions[0].versionIndex == alternateVersion,
                      "missing persisted edition recovers to matched same-platform media");
            }
            if (!M12_Config_Load(&fallbackConfig, NULL) ||
                strcmp(fallbackConfig.gameVersionId[0], "pc34-multi") != 0) {
                fprintf(stderr, "fallback config detail: id=%s\n",
                        fallbackConfig.gameVersionId[0]);
                CHECK(0, "recovered edition replaces the unavailable persisted ID");
            }
            {
                int frenchDm2Version = M12_AssetStatus_FindVersionIndex(
                    "dm2", "pc-fr");
                const M12_AssetVersionStatus* frenchDm2 = frenchDm2Version < 0 ? NULL :
                    M12_AssetStatus_GetVersion(&menu->assetStatus, "dm2",
                                               (size_t)frenchDm2Version);
                if (!frenchDm2 || !frenchDm2->matched ||
                    menu->gameOptions[2].architectureIndex != M12_ARCH_PC ||
                    menu->gameOptions[2].versionIndex != frenchDm2Version) {
                    fprintf(stderr,
                            "DM2 fallback detail: found=%d matched=%d requested=%d actual=%d architecture=%d dataDir=%s\n",
                            frenchDm2Version, frenchDm2 ? frenchDm2->matched : 0,
                            frenchDm2Version, menu->gameOptions[2].versionIndex,
                            menu->gameOptions[2].architectureIndex,
                            M12_AssetStatus_GetDataDir(&menu->assetStatus));
                }
                CHECK(frenchDm2 && frenchDm2->matched &&
                      menu->gameOptions[2].architectureIndex == M12_ARCH_PC &&
                      menu->gameOptions[2].versionIndex == frenchDm2Version,
                      "missing persisted DM2 English PC edition recovers to authentic French PC media");
            }
            if (!M12_Config_Load(&fallbackConfig, NULL) ||
                strcmp(fallbackConfig.gameVersionId[2], "pc-fr") != 0) {
                fprintf(stderr, "DM2 fallback config detail: id=%s\n",
                        fallbackConfig.gameVersionId[2]);
                CHECK(0, "recovered DM2 edition replaces the unavailable persisted ID");
            }
            {
                int alternateCsbVersion = M12_AssetStatus_FindVersionIndex(
                    "csb", "amiga31-multi");
                const M12_AssetVersionStatus* alternateCsb = alternateCsbVersion < 0 ? NULL :
                    M12_AssetStatus_GetVersion(&menu->assetStatus, "csb",
                                               (size_t)alternateCsbVersion);
                CHECK(alternateCsb && alternateCsb->matched &&
                      menu->gameOptions[1].architectureIndex == M12_ARCH_AMIGA &&
                      menu->gameOptions[1].versionIndex == alternateCsbVersion,
                      "missing persisted CSB Amiga English edition recovers to authentic multilingual media");
            }
            if (!M12_Config_Load(&fallbackConfig, NULL) ||
                strcmp(fallbackConfig.gameVersionId[1], "amiga31-multi") != 0) {
                fprintf(stderr, "CSB fallback config detail: id=%s\n",
                        fallbackConfig.gameVersionId[1]);
                CHECK(0, "recovered CSB edition replaces the unavailable persisted ID");
            }
            if (!failures) {
                int alternateCsbVersion = M12_AssetStatus_FindVersionIndex(
                    "csb", "amiga31-multi");
                M12_LaunchIntent recoveredIntent;
                M11_GameViewState* recoveredView;
                const CSB_V1_BootProfile* profile;
                M11_BootProbeReceipt boot;
                int frame;
                menu->selectedIndex = 1;
                menu->activatedIndex = 1;
                menu->launchRequested = 1;
                menu->settings.graphicsIndex = M12_PRESENTATION_V1_ORIGINAL;
                menu->gameOptions[1].architectureIndex = M12_ARCH_AMIGA;
                menu->gameOptions[1].versionIndex = alternateCsbVersion;
                recoveredIntent = M12_StartupMenu_GetLaunchIntent(menu);
                CHECK(recoveredIntent.valid && recoveredIntent.gameId &&
                      recoveredIntent.versionId &&
                      strcmp(recoveredIntent.gameId, "csb") == 0 &&
                      strcmp(recoveredIntent.versionId, "amiga31-multi") == 0,
                      "recovered CSB edition produces a valid authenticated launch intent");
                recoveredView = (M11_GameViewState*)SDL_calloc(1,
                                                               sizeof(*recoveredView));
                CHECK(recoveredView != NULL,
                      "allocate game view for recovered CSB edition");
                if (recoveredView && recoveredIntent.valid) {
                    M11_GameView_Init(recoveredView);
                    CHECK(M11_GameView_OpenSelectedMenuEntry(recoveredView,
                                                              menu) == 1,
                          "recovered CSB edition opens through M12-to-M11 handoff");
                    profile = (const CSB_V1_BootProfile*)recoveredView->csbBootProfile;
                    CHECK(recoveredView->active &&
                          recoveredView->startedFromLauncher &&
                          recoveredView->sourceKind == M11_GAME_SOURCE_CSB_BOOT &&
                          strcmp(recoveredView->sourceId, "csb") == 0 && profile &&
                          profile->variant_id == CSB_V1_VARIANT_AMIGA31_MULTI,
                          "recovered CSB edition binds its source-owned A31M runtime");
                    if (recoveredView->active && profile &&
                        profile->variant_id == CSB_V1_VARIANT_AMIGA31_MULTI) {
                        /* A31M starts in native TITL.DAT, then waits for its
                         * source APPB language selection before entering C03. */
                        for (frame = 0; frame < 2000 &&
                             recoveredView->csbAmigaTitlVbl < 606u; ++frame) {
                            (void)M11_GameView_AdvanceIdleTick(recoveredView);
                        }
                        CHECK(recoveredView->csbState.startup_title_active &&
                              recoveredView->csbAmigaAppbSelectionActive &&
                              recoveredView->csbAmigaTitlVbl >= 606u,
                              "recovered CSB A31M advances authentic TITL.DAT to APPB");
                        CHECK(M11_GameView_HandlePointerButtonRelease(
                                  recoveredView, 99, 100,
                                  DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                                  M11_GAME_INPUT_REDRAW &&
                              !recoveredView->csbAmigaAppbSelectionActive &&
                              recoveredView->csbState.startup_entrance_active &&
                              profile->runtime.state == CSB_STATE_GAME,
                              "recovered CSB A31M APPB selection enters native Prison");
                        CHECK(M11_GameView_HandlePointerButton(
                                  recoveredView, 250, 50,
                                  DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                                  M11_GAME_INPUT_REDRAW &&
                              recoveredView->csbState.startup_entrance_opening_active,
                              "recovered CSB A31M accepts the source Prison Enter action");
                        for (frame = 0; frame < 64 &&
                             recoveredView->csbState.startup_entrance_active;
                             ++frame) {
                            (void)M11_GameView_AdvanceIdleTick(recoveredView);
                        }
                        CHECK(frame < 64 &&
                              !recoveredView->csbState.startup_entrance_active &&
                              recoveredView->csbState.startup_entrance_dismissed &&
                              profile->runtime.state == CSB_STATE_GAME &&
                              M11_GameView_GetBootProbeReceipt(recoveredView,
                                                               &boot) == 1 &&
                              boot.levelLoaded && boot.mapIndex >= 0,
                              "recovered CSB A31M completes its native entrance into loaded gameplay");
                    }
                    M11_GameView_Shutdown(recoveredView);
                    SDL_free(recoveredView);
                } else if (recoveredView) {
                    SDL_free(recoveredView);
                }
            }
            if (!failures) {
                M12_LaunchIntent recoveredIntent;
                M11_GameViewState* recoveredView;
                M11_BootProbeReceipt boot;
                unsigned char framebuffer[320u * 200u];
                menu->selectedIndex = 0;
                menu->activatedIndex = 0;
                menu->launchRequested = 1;
                menu->settings.graphicsIndex = M12_PRESENTATION_V1_ORIGINAL;
                menu->gameOptions[0].architectureIndex = M12_ARCH_PC;
                menu->gameOptions[0].versionIndex = alternateVersion;
                recoveredIntent = M12_StartupMenu_GetLaunchIntent(menu);
                CHECK(recoveredIntent.valid && recoveredIntent.gameId &&
                      recoveredIntent.versionId &&
                      strcmp(recoveredIntent.gameId, "dm1") == 0 &&
                      strcmp(recoveredIntent.versionId, "pc34-multi") == 0,
                      "recovered DM1 edition produces a valid authenticated launch intent");
                recoveredView = (M11_GameViewState*)SDL_calloc(1,
                                                               sizeof(*recoveredView));
                CHECK(recoveredView != NULL,
                      "allocate game view for recovered DM1 edition");
                if (recoveredView && recoveredIntent.valid) {
                    M11_GameView_Init(recoveredView);
                    CHECK(M11_GameView_OpenSelectedMenuEntry(recoveredView,
                                                              menu) == 1,
                          "recovered DM1 edition opens through M12-to-M11 handoff");
                    CHECK(recoveredView->active &&
                          recoveredView->startedFromLauncher &&
                          recoveredView->sourceKind == M11_GAME_SOURCE_BUILTIN_CATALOG &&
                          strcmp(recoveredView->sourceId, "dm1") == 0,
                          "recovered DM1 edition binds its source-owned PC runtime");
                    if (recoveredView->active &&
                        recoveredView->sourceKind ==
                            M11_GAME_SOURCE_BUILTIN_CATALOG &&
                        strcmp(recoveredView->sourceId, "dm1") == 0) {
                        memset(framebuffer, 0, sizeof(framebuffer));
                        M11_GameView_Draw(recoveredView, framebuffer, 320, 200);
                        (void)M11_GameView_AdvanceIdleTick(recoveredView);
                        CHECK(M11_GameView_GetBootProbeReceipt(recoveredView,
                                                               &boot) == 1 &&
                              boot.levelLoaded && boot.mapIndex >= 0 &&
                              recoveredView->world.dungeon &&
                              recoveredView->world.dungeon->loaded &&
                              recoveredView->world.things &&
                              recoveredView->world.things->loaded,
                              "recovered DM1 PC34 source receipt reaches loaded first gameplay runtime");
                    }
                    M11_GameView_Shutdown(recoveredView);
                    SDL_free(recoveredView);
                } else if (recoveredView) {
                    SDL_free(recoveredView);
                }
            }
            if (!failures) {
                run_dm2_m12_dos_or_mac_handoff(menu, "pc-fr", M12_ARCH_PC,
                                               DM2_PLATFORM_PC_FR);
            }
        }
        if (alternateArchive[0]) (void)SDL_RemovePath(alternateArchive);
        if (alternateCsbArchive[0]) (void)SDL_RemovePath(alternateCsbArchive);
        if (alternateDm2Archive[0]) (void)SDL_RemovePath(alternateDm2Archive);
        if (alternateSwoosh[0]) (void)SDL_RemovePath(alternateSwoosh);
        if (alternateDm1Dir[0]) (void)SDL_RemovePath(alternateDm1Dir);
        if (alternateCsbDir[0]) (void)SDL_RemovePath(alternateCsbDir);
        if (alternateDm2Dir[0]) (void)SDL_RemovePath(alternateDm2Dir);
        if (alternateRoot[0]) (void)SDL_RemovePath(alternateRoot);
    }

cleanup:
    if (menu) { M12_StartupMenu_Destroy(menu); SDL_free(menu); }
    (void)remove(configPath);
    SDL_Quit();
    if (!failures) puts("PASS: persisted original root launches explicit and AUTO DM1, CSB, and DM2 editions");
    return failures ? 1 : 0;
}
