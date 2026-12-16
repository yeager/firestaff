#include "menu_startup_m12.h"
#include "csb_v1_boot.h"
#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "csb_v1_runtime_pc34_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures = 0;

#define CHECK(expr) do { \
    if (!(expr)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); \
        failures++; \
    } \
} while (0)

/*
 * CSB V1 launcher/profile regression.
 *
 * This mirrors the DM1 required-complete launch gate:
 * when the required CSB hash set is complete (GRAPHICS + DUNGEON),
 * the V1 launcher must request a launch even if optional CSB extras
 * are absent. The optional extras here are the same non-gating pieces
 * the CSB runtime may use for presentation only (intro/title/media
 * variations), but they are intentionally not part of the launch gate.
 *
 * Source-lock boundary:
 *   ReDMCSB ENTRANCE.C F0806 lines 409-441
 *   ReDMCSB LOADSAVE.C F0435 lines 1940-1944
 */
static const char* kCsbGameId = "csb";
static const char* kCsbTitle = "CHAOS STRIKES BACK";
static const char* kCsbVersionId = "st20-21-en";
static const char* kCsbVersionLabel = "Atari ST 2.0/2.1 English";
static const char* kCsbVersionShortLabel = "ST 2.1 EN";
static const char* kCsbGraphicsMd5 = "ebf6a57af3f27782e358c0490bfd2f2e";
static const char* kCsbDungeonMd5 = "6695d2acebce49f95db1d8f3a5c733de";
static const char* kCsbAssetRoot = "/missing/firestaff-test-csb-required";
static const char* kCsbRuntimeDir = "/missing/firestaff-test-csb-required/csb";
static const char* kCsbGraphicsPath = "/missing/firestaff-test-csb-required/csb/GRAPHICS.DAT";
static const char* kCsbDungeonPath = "/missing/firestaff-test-csb-required/csb/DUNGEON.DAT";
static const int kCsbGameIndex = 1;

static void seed_csb_v1_complete_required_state(M12_StartupMenuState* state) {
    M12_AssetVersionStatus* version;
    M12_AssetRequiredFileStatus* graphics;
    M12_AssetRequiredFileStatus* dungeon;

    M12_StartupMenu_InitWithDataDir(state, kCsbAssetRoot, NULL);

    /* Required files matched; optional assets are absent and must not
     * affect the launch gate. We model that by leaving the original-file
     * candidate marker clear and only populating the required CSB set. */
    state->assetStatus.csbAvailable = 1;
    state->assetStatus.dm1Available = 0;
    state->assetStatus.dm2Available = 0;
    state->assetStatus.nexusAvailable = 0;
    state->assetStatus.theronAvailable = 0;
    state->assetStatus.originalFileCandidateFound = 0;
    state->assetStatus.v22_modern_assets_installed = 0;

    state->entries[kCsbGameIndex].title = kCsbTitle;
    state->entries[kCsbGameIndex].gameId = kCsbGameId;
    state->entries[kCsbGameIndex].kind = M12_MENU_ENTRY_GAME;
    state->entries[kCsbGameIndex].sourceKind = M12_MENU_SOURCE_BUILTIN_CATALOG;
    state->entries[kCsbGameIndex].available = 1;

    version = &state->assetStatus.versions[kCsbGameIndex][4];
    memset(version, 0, sizeof(*version));
    version->gameId = kCsbGameId;
    version->versionId = kCsbVersionId;
    version->label = kCsbVersionLabel;
    version->shortLabel = kCsbVersionShortLabel;
    version->matched = 1;
    snprintf(version->matchedPath, sizeof(version->matchedPath), "%s", kCsbGraphicsPath);
    snprintf(version->matchedMd5, sizeof(version->matchedMd5), "%s", kCsbGraphicsMd5);

    state->assetStatus.requiredFileCounts[kCsbGameIndex] = 2U;

    graphics = &state->assetStatus.requiredFiles[kCsbGameIndex][0];
    memset(graphics, 0, sizeof(*graphics));
    graphics->gameId = kCsbGameId;
    graphics->roleId = "graphics";
    graphics->label = "GRAPHICS.DAT";
    graphics->required = 1;
    graphics->matched = 1;
    snprintf(graphics->matchedPath, sizeof(graphics->matchedPath), "%s", kCsbGraphicsPath);
    snprintf(graphics->matchedHash, sizeof(graphics->matchedHash), "%s", kCsbGraphicsMd5);

    dungeon = &state->assetStatus.requiredFiles[kCsbGameIndex][1];
    memset(dungeon, 0, sizeof(*dungeon));
    dungeon->gameId = kCsbGameId;
    dungeon->roleId = "dungeon";
    dungeon->label = "DUNGEON.DAT";
    dungeon->required = 1;
    dungeon->matched = 1;
    snprintf(dungeon->matchedPath, sizeof(dungeon->matchedPath), "%s", kCsbDungeonPath);
    snprintf(dungeon->matchedHash, sizeof(dungeon->matchedHash), "%s", kCsbDungeonMd5);

    state->settings.graphicsIndex = M12_PRESENTATION_V1_ORIGINAL;
    state->settings.rendererBackendIndex = M12_RENDERER_BACKEND_SOFTWARE;
    state->gameOptions[kCsbGameIndex].versionIndex = 4;
    state->gameOptions[kCsbGameIndex].architectureIndex = M12_ARCH_ATARI_ST;
    state->gameOptions[kCsbGameIndex].presentationModeIndex = M12_PRESENTATION_V1_ORIGINAL;
    state->activatedIndex = kCsbGameIndex;
    state->selectedIndex = kCsbGameIndex;
    state->view = M12_MENU_VIEW_GAME_OPTIONS;
    /* This fixture tests the canonical launch gate after a platform card has
     * already been chosen.  The interactive menu now enters GAME_OPTIONS at
     * stage 0 to present platform cards first; leaving the zero-initialized
     * stage here would only select that card and never exercise the gate. */
    state->gameCardFlowStage = 2;
    state->gameOptSelectedRow = M12_GAME_OPT_ROW_COUNT;
}

static void check_csb_metadata_does_not_cross_boot_runtime_boundary(
    const M12_LaunchIntent* intent,
    const M12_AssetRequiredFileStatus* graphics,
    const M12_AssetRequiredFileStatus* dungeon) {
    CSB_V1_BootProfile profile;

    CHECK(intent && intent->valid == 1);
    CHECK(graphics && graphics->matched == 1);
    CHECK(dungeon && dungeon->matched == 1);
    csb_v1_boot_profile_init(&profile);
    snprintf(profile.asset_root, sizeof(profile.asset_root), "%s", kCsbRuntimeDir);
    snprintf(profile.graphics_path, sizeof(profile.graphics_path), "%s", graphics->matchedPath);
    snprintf(profile.dungeon_path, sizeof(profile.dungeon_path), "%s", dungeon->matchedPath);
    snprintf(profile.graphics_md5, sizeof(profile.graphics_md5), "%s", graphics->matchedHash);
    snprintf(profile.dungeon_md5, sizeof(profile.dungeon_md5), "%s", dungeon->matchedHash);
    snprintf(profile.version_id, sizeof(profile.version_id), "%s", intent->versionId);
    profile.graphics_verified = 1;
    profile.dungeon_verified = 1;
    profile.assets_verified = 1;
    profile.variant_id = CSB_V1_VARIANT_REFERENCE_I34_EN;
    profile.graphics_kind = CSB_V1_ASSET_GFX_ARCHIVE_GRAPHICS;
    profile.entrance_map_index = 255U;
    profile.start_map_index = 0U;

    /* Metadata is not media.  A launcher state that merely says "matched"
     * must not manufacture GRAPHICS.DAT/DUNGEON.DAT or open runtime from a
     * fixture-shaped path.  Real corpus coverage below exercises the positive
     * startup path only when original files have actually been staged. */
    CHECK(csb_v1_boot_enter_game(&profile) != 0);
    CHECK(profile.state == CSB_V1_BOOT_STATE_ASSETS_READY);
    CHECK(profile.runtime.dungeon_handle == NULL);
    CHECK(csb_v1_dungeon_get_current() == NULL);

    csb_v1_boot_cleanup(&profile);
    CHECK(profile.runtime.dungeon_handle == NULL &&
          csb_v1_dungeon_get_current() == NULL);
}

static void check_csb_v1_required_complete_launches(void) {
    M12_StartupMenuState state;
    M12_LaunchIntent intent;
    const M12_AssetRequiredFileStatus* graphics;
    const M12_AssetRequiredFileStatus* dungeon;

    seed_csb_v1_complete_required_state(&state);

    CHECK(M12_AssetStatus_GameHasCompleteHashSet(kCsbGameId) == 1);
    CHECK(M12_AssetStatus_GameRequiredFileCount(kCsbGameId) == 2U);
    CHECK(M12_AssetStatus_GameVerifiedFileCount(kCsbGameId) == 2U);
    CHECK(M12_AssetStatus_GameAvailable(&state.assetStatus, kCsbGameId) == 1);
    CHECK(state.entries[kCsbGameIndex].available == 1);

    CHECK(M12_AssetStatus_GetRequiredFileCount(&state.assetStatus, kCsbGameId) == 2U);
    graphics = M12_AssetStatus_GetRequiredFile(&state.assetStatus, kCsbGameId, 0U);
    dungeon = M12_AssetStatus_GetRequiredFile(&state.assetStatus, kCsbGameId, 1U);
    CHECK(graphics && graphics->matched == 1);
    CHECK(graphics && graphics->label && strcmp(graphics->label, "GRAPHICS.DAT") == 0);
    CHECK(dungeon && dungeon->matched == 1);
    CHECK(dungeon && dungeon->label && strcmp(dungeon->label, "DUNGEON.DAT") == 0);

    CHECK(M12_AssetStatus_HasOriginalFileCandidate(&state.assetStatus) == 0);

    M12_StartupMenu_HandleInput(&state, M12_MENU_INPUT_ACCEPT);
    CHECK(state.launchRequested == 1);
    CHECK(state.quickResumeLaunchRequested == 0);
    CHECK(state.view == M12_MENU_VIEW_MESSAGE);
    CHECK(state.messageLine1 && state.messageLine1[0] != '\0');

    intent = M12_StartupMenu_GetLaunchIntent(&state);
    CHECK(intent.valid == 1);
    CHECK(intent.gameId && strcmp(intent.gameId, kCsbGameId) == 0);
    check_csb_metadata_does_not_cross_boot_runtime_boundary(&intent,
                                                            graphics, dungeon);
}

static void check_real_csb_startup_session_if_available(void) {
    const char* explicit_dir = getenv("FIRESTAFF_CSB_REAL_DATA_DIR");
    const char* home = getenv("HOME");
    char default_dir[512];
    const char* data_dir = explicit_dir;
    CSB_V1_BootStartupLaunch_PC34 launch;
    CSB_V1_BootStartupRuntimeReceipt_PC34 receipt;
    CSB_V1_StartupRuntimeAssetSession_PC34 session;

    if (!data_dir || !data_dir[0]) {
        if (!home || !home[0]) {
            puts("SKIP: CSB real startup session: HOME is unset");
            return;
        }
        snprintf(default_dir, sizeof(default_dir), "%s/.firestaff/data", home);
        data_dir = default_dir;
    }
    if (!data_dir || !data_dir[0]) {
        puts("SKIP: CSB real startup session: no real data dir");
        return;
    }

    memset(&launch, 0, sizeof(launch));
    memset(&receipt, 0, sizeof(receipt));
    csb_v1_boot_startup_runtime_asset_session_init_pc34(&session);
    if (!csb_v1_boot_startup_launch_alloc_pc34(
            data_dir, NULL, NULL, NULL, NULL, &launch)) {
        puts("SKIP: CSB real startup session: canonical files not present");
        csb_v1_boot_startup_launch_cleanup_pc34(&launch);
        return;
    }
    CHECK(csb_v1_boot_startup_launch_detach_runtime_pc34(&launch, &receipt));
    CHECK(csb_v1_boot_startup_runtime_asset_session_open_pc34(
        receipt.profile, &session));
    CHECK(session.valid == 1);
    CHECK(session.title_presents_ready == 1);
    CHECK(session.title_chaos_ready == 1);
    CHECK(session.title_strikes_back_ready == 1);
    CHECK(session.entrance_assets_ready == 1);
    CHECK(session.door_assets_ready == 1);
    CHECK(session.rejects_legacy_wrappers == 1);
    CHECK(session.surfaces.surfaces[
              CSB_V1_STARTUP_RUNTIME_SURFACE_TITLE_PC34].width == 320);
    CHECK(session.surfaces.surfaces[
              CSB_V1_STARTUP_RUNTIME_SURFACE_TITLE_PC34].height >= 153);
    csb_v1_boot_startup_runtime_asset_session_release_pc34(&session);
    csb_v1_boot_startup_launch_cleanup_pc34(&launch);
}

int main(void) {
    check_real_csb_startup_session_if_available();
    check_csb_v1_required_complete_launches();

    if (failures) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    puts("ok: CSB V1 rejects launcher metadata without original bytes; real startup remains corpus-gated");
    return 0;
}
