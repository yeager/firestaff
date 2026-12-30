/*
 * Contract fixture only. The values below deliberately model receipt states
 * without game bytes, so this test must never be cited as a real-media boot
 * or gameplay proof. Real data is covered by
 * test_m11_direct_launch_prepare_all_games.c.
 */

#include "menu_startup_m12.h"
#include "firestaff/dm1/v1/startup_sequence_pc34_compat.h"
#include "nexus_v1_launcher.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    const char* gameId;
    const char* statusLabel;
    const char* detailLabel;
    const char* pathLabel;
    const char* contractLabel;
    const char* captureLabel;
    int stepCount;
} ExpectedBootReceipt;

static int expect(int condition, const char* message) {
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        return 0;
    }
    return 1;
}

static void mark_game_ready(M12_StartupMenuState* state, int slot, const char* gameId) {
    if (!state || slot < 0 || slot >= M12_CONFIG_GAME_COUNT || !gameId) {
        return;
    }
    state->assetStatus.originalFileCandidateFound = 1;
    if (strcmp(gameId, "dm1") == 0) {
        M12_AssetRequiredFileStatus* graphics;
        M12_AssetRequiredFileStatus* dungeon;
        state->assetStatus.dm1Available = 1;
        state->assetStatus.requiredFileCounts[slot] = 2U;
        graphics = &state->assetStatus.requiredFiles[slot][0];
        memset(graphics, 0, sizeof(*graphics));
        graphics->gameId = "dm1";
        graphics->roleId = "graphics";
        graphics->label = "GRAPHICS.DAT";
        graphics->required = 1;
        graphics->matched = 1;
        snprintf(graphics->matchedPath, sizeof(graphics->matchedPath),
                 "/tmp/firestaff-test/dm1/GRAPHICS.DAT");
        snprintf(graphics->matchedHash, sizeof(graphics->matchedHash),
                 "fa6b1aa29e191418713bf2cda93d962e");
        dungeon = &state->assetStatus.requiredFiles[slot][1];
        memset(dungeon, 0, sizeof(*dungeon));
        dungeon->gameId = "dm1";
        dungeon->roleId = "dungeon";
        dungeon->label = "DUNGEON.DAT";
        dungeon->required = 1;
        dungeon->matched = 1;
        snprintf(dungeon->matchedPath, sizeof(dungeon->matchedPath),
                 "/tmp/firestaff-test/dm1/DUNGEON.DAT");
        snprintf(dungeon->matchedHash, sizeof(dungeon->matchedHash),
                 "766450c940651fc021c92fe5d0d0b3a6");
    } else if (strcmp(gameId, "csb") == 0) {
        state->assetStatus.csbAvailable = 1;
    } else if (strcmp(gameId, "dm2") == 0) {
        state->assetStatus.dm2Available = 1;
    } else if (strcmp(gameId, "nexus") == 0) {
        state->assetStatus.nexusAvailable = 1;
    } else if (strcmp(gameId, "theron") == 0) {
        state->assetStatus.theronAvailable = 1;
    }
    state->assetStatus.versions[slot][0].gameId = gameId;
    state->assetStatus.versions[slot][0].versionId = "synthetic-ready";
    state->assetStatus.versions[slot][0].label = "Synthetic ready";
    state->assetStatus.versions[slot][0].shortLabel = "READY";
    state->assetStatus.versions[slot][0].matched = 1;
    state->entries[slot].available = 1;
    state->gameOptions[slot].architectureIndex = M12_ARCH_AUTO;
    state->gameOptions[slot].versionIndex = 0;
    state->gameOptions[slot].presentationModeIndex =
        M12_PRESENTATION_V1_ORIGINAL;
    if (strcmp(gameId, "dm1") == 0) {
        M12_DM1HoCPresentedCaptureReceipt receipt;
        memset(&receipt, 0, sizeof(receipt));
        receipt.handled = 1;
        receipt.presentedCaptureReady = 1;
        receipt.hostWindowPresent = 1;
        receipt.capturedFromMacWindow = 1;
        receipt.capturedFromReleaseApp = 1;
        receipt.width = 320;
        receipt.height = 200;
        receipt.byteCount = 320 * 200 * 4;
        receipt.framebufferHash = 0x4d31324du;
        receipt.consumerMask =
            DM1_V1_HOC_CAPTURE_CONSUMER_HOST_RENDER_PC34 |
            DM1_V1_HOC_CAPTURE_CONSUMER_M11_BOOT_PROBE_PC34 |
            DM1_V1_HOC_CAPTURE_CONSUMER_M12_STARTUP_PC34;
        receipt.chainHash =
            dm1_v1_startup_hoc_presented_capture_chain_hash_pc34(
                receipt.width,
                receipt.height,
                receipt.byteCount,
                receipt.framebufferHash,
                receipt.consumerMask);
        (void)M12_StartupMenu_SetDM1HoCPresentedCaptureReceipt(state,
                                                               &receipt);
    }
}

int main(void) {
    static const ExpectedBootReceipt expected[] = {
        {"dm1", "FULL START READY", "SWSH, TITLE, ENTRANCE, HOC", "DM1 FULL START",
         "DM1 MEDIA + ENTRANCE + HOC RECEIPTS", "DM1 HOC RENDER CAPTURE PROOF", 7},
        {"csb", "BOOT READY", "SWSH, TITLE, ENTRANCE, UTILITY", "CSB BOOT PATH",
         "CSB STARTUP CAPTURE RECEIPT", "CSB TITLE + HUD CAPTURE PROOF", 7},
        {"dm2", "START MENU READY", "TITLE, SAVE MENU, FIRST HUD", "DM2 START MENU",
         "DM2 STARTUP HOST VIEW RECEIPT", "DM2 TITLE TIMING CAPTURE PROOF", 6},
        {"nexus", "TITLE MENU READY", "TITLE, WARNING, SAVE, CHAMPIONS",
         "NEXUS TITLE MENU",
         "NEXUS HOST-CALLER/FULL-START PACKAGE RECEIPTS", "NEXUS TIMING CAPTURE PROOF", 7},
        {"theron", "TRACK 02 READY", "TRACK 02, TITLE, STAGE, SOUL ROOM", "THERON TRACK 02",
         "THERON FULL START HOST VIEW RECEIPT", "THERON TRACK 02 REAL GRAPHICS PROOF", 7},
    };
    M12_StartupMenuState state;
    M12_StartupMenuInitOptions initOptions;
    M12_LaunchIntent intent;
    int i;
    const unsigned int fullMask = M12_STARTUP_BOOT_STEP_DATA |
                                  M12_STARTUP_BOOT_STEP_VERSION |
                                  M12_STARTUP_BOOT_STEP_STARTUP_MENU |
                                  M12_STARTUP_BOOT_STEP_FULL_GRAPHICS |
                                  M12_STARTUP_BOOT_STEP_CONTRACT |
                                  M12_STARTUP_BOOT_STEP_CAPTURE;

    memset(&initOptions, 0, sizeof(initOptions));
    initOptions.skipScreenshotGalleryScan = 1;
    M12_StartupMenu_InitWithOptions(&state,
                                    "/tmp/firestaff-test-no-assets",
                                    NULL,
                                    &initOptions);
    /* Contract labels are asserted in English regardless of the host locale. */
    state.settings.languageIndex = 0;
    state.languageExplicit = 1;
    state.view = M12_MENU_VIEW_MAIN;
    {
        M12_DM1HoCPresentedCaptureReceipt badReceipt;
        memset(&badReceipt, 0, sizeof(badReceipt));
        badReceipt.handled = 1;
        badReceipt.presentedCaptureReady = 1;
        badReceipt.hostWindowPresent = 1;
        badReceipt.capturedFromMacWindow = 1;
        badReceipt.capturedFromReleaseApp = 1;
        badReceipt.width = 320;
        badReceipt.height = 200;
        badReceipt.byteCount = 320 * 200 * 4;
        badReceipt.framebufferHash = 0x4d31324du;
        badReceipt.consumerMask =
            DM1_V1_HOC_CAPTURE_CONSUMER_HOST_RENDER_PC34 |
            DM1_V1_HOC_CAPTURE_CONSUMER_M11_BOOT_PROBE_PC34 |
            DM1_V1_HOC_CAPTURE_CONSUMER_M12_STARTUP_PC34;
        badReceipt.chainHash =
            dm1_v1_startup_hoc_presented_capture_chain_hash_pc34(
                badReceipt.width,
                badReceipt.height,
                badReceipt.byteCount,
                badReceipt.framebufferHash,
                badReceipt.consumerMask) ^ 0x35u;
        if (!expect(M12_StartupMenu_SetDM1HoCPresentedCaptureReceipt(
                        &state,
                        &badReceipt) == 0,
                    "M12 should reject stale DM1 HoC presented-capture chain through DM1 import receipt")) return 1;
        if (!expect(state.dm1HoCPresentedCaptureReceipt.handled == 0,
                    "rejected DM1 HoC presented capture should not be stored")) return 1;
    }
    for (i = 0; i < M12_CONFIG_GAME_COUNT; ++i) {
        M12_StartupBootReadiness boot;
        M12_StartupLaunchGate gate;
        int m11TitleHandoff = strcmp(expected[i].gameId, "dm1") != 0;
        mark_game_ready(&state, i, expected[i].gameId);
        if (!expect(M12_StartupMenu_GetBootReadiness(&state, i, &boot) == 1,
                    "boot readiness receipt should build")) return 1;
        if (!expect(boot.handled == 1, "game entry should be handled")) return 1;
        if (!expect(boot.supported == 1, "game should be supported by startup receipt")) return 1;
        if (!expect(boot.dataReady == 1, "game data should be ready")) return 1;
        if (!expect(boot.versionReady == 1, "selected version should be ready")) return 1;
        if (!expect(boot.startupMenuReady == 1 &&
                    boot.fullStartGraphicsReady == !m11TitleHandoff,
                    "verified data should admit only the proven startup route")) return 1;
        if (!expect(boot.startupContractExpected == 1 &&
                    boot.startupContractReady == !m11TitleHandoff &&
                    boot.packagedCaptureExpected == 1 &&
                    boot.packagedCaptureReady == !m11TitleHandoff,
                    "M11-owned title handoff must not claim prelaunch graphics/capture proof")) return 1;
        if (strcmp(expected[i].gameId, "dm1") == 0) {
            if (!expect(boot.dm1HoCRealAssetCaptureReady == 1 &&
                        boot.dm1HoCMacWindowCaptureReady == 1 &&
                        boot.dm1HoCReleaseAppCaptureReady == 1 &&
                        boot.dm1HoCHostCaptureRouteReady == 1 &&
                        boot.dm1HoCReleaseCaptureOwnershipReady == 1 &&
                        boot.dm1HoCHostRenderConsumerReady == 1 &&
                        boot.dm1HoCM12CaptureConsumerReady == 1 &&
                        boot.dm1HoCLaunchPathReady == 1 &&
                        boot.dm1HoCRequiredAssetCaptureReady == 1 &&
                        boot.dm1HoCReceiptOnlyConsumerReady == 1 &&
                        boot.dm1HoCNoHostFallbackVisualsReady == 1 &&
                        boot.dm1HoCLowerLevelHelpersReady == 1 &&
                        boot.dm1HoCHostDrawUsesOwnedReceiptReady == 1 &&
                        boot.dm1HoCHostDrawConsumesBackingAssetReady == 1 &&
                        boot.dm1HoCHostDrawRejectsBackingFallbackReady == 1 &&
                        boot.dm1HoCHoCAssetCaptureReady == 1 &&
                        boot.dm1HoCHostWindowCaptureReady == 1 &&
                        boot.dm1HoCPresentedCaptureReady == 1 &&
                        boot.dm1HoCPresentedCaptureWidth == 320 &&
                        boot.dm1HoCPresentedCaptureHeight == 200 &&
                        boot.dm1HoCPresentedCaptureGeometryReady == 1 &&
                        boot.dm1HoCPresentedCapturePixelsReady == 1 &&
                        boot.dm1HoCPresentedCaptureBytes == 320 * 200 * 4 &&
                        boot.dm1HoCPresentedCaptureHash != 0u &&
                        boot.dm1HoCPresentedCaptureChainReady == 1 &&
                        boot.dm1HoCPresentedCaptureConsumerMask ==
                            (DM1_V1_HOC_CAPTURE_CONSUMER_HOST_RENDER_PC34 |
                             DM1_V1_HOC_CAPTURE_CONSUMER_M11_BOOT_PROBE_PC34 |
                             DM1_V1_HOC_CAPTURE_CONSUMER_M12_STARTUP_PC34) &&
                        boot.dm1HoCPresentedCaptureChainHash != 0u &&
                        boot.dm1HoCOpenedEntranceFrameReady == 1 &&
                        boot.dm1HoCHallMirrorOverlayReady == 1 &&
                        boot.dm1HoCBlockedEnterUntilChampionReady == 1 &&
                        boot.dm1HoCRenderCommandCount == 3,
                        "DM1 M12 boot readiness should consume HoC release/app capture ownership receipt")) return 1;
        }
        if (!expect(boot.expectedStepMask == fullMask,
                    "boot receipt should expose the full expected startup proof mask")) return 1;
        if (!expect(boot.readyStepMask ==
                        (m11TitleHandoff ? (M12_STARTUP_BOOT_STEP_DATA |
                                            M12_STARTUP_BOOT_STEP_VERSION |
                                            M12_STARTUP_BOOT_STEP_STARTUP_MENU)
                               : fullMask),
                    "boot receipt should expose only proven startup steps")) return 1;
        if (!expect(boot.blockedStepMask ==
                        (m11TitleHandoff ? (fullMask &
                                  ~(M12_STARTUP_BOOT_STEP_DATA |
                                    M12_STARTUP_BOOT_STEP_VERSION |
                                    M12_STARTUP_BOOT_STEP_STARTUP_MENU))
                               : 0u),
                    "boot receipt should retain startup steps owned by M11")) return 1;
        if (!expect(boot.startupStepCount == expected[i].stepCount,
                    "startup step count should match the game boot path")) return 1;
        if (!expect(boot.startupStepReadyCount ==
                        (m11TitleHandoff ? 3 : expected[i].stepCount),
                    "startup ready count should reflect proven steps")) return 1;
        if (!expect(boot.nextStepLabel &&
                    strcmp(boot.nextStepLabel,
                           m11TitleHandoff ? "TITLE START" : "READY") == 0,
                    "boot receipt should report its actual next startup step")) return 1;
        if (!expect(boot.startupPathLabel &&
                    strcmp(boot.startupPathLabel, expected[i].pathLabel) == 0,
                    "boot path label should match game")) return 1;
        if (!expect(boot.startupContractLabel &&
                    strcmp(boot.startupContractLabel, expected[i].contractLabel) == 0,
                    "startup contract label should match game-owned receipt")) return 1;
        if (!expect(boot.packagedCaptureLabel &&
                    strcmp(boot.packagedCaptureLabel, expected[i].captureLabel) == 0,
                    "packaged capture label should match game startup proof")) return 1;
        if (!expect(boot.activeProofLabel &&
                    strcmp(boot.activeProofLabel,
                           m11TitleHandoff ? "VERIFIED SOURCE DATA" :
                                   expected[i].captureLabel) == 0,
                    "active proof label should name the current proof")) return 1;
        if (!expect(strcmp(M12_StartupMenu_GetEntryCaptureProofLabel(&state, i),
                           expected[i].captureLabel) == 0,
                    "public capture proof label should match game startup proof")) return 1;
        if (!expect(boot.statusLabel &&
                    strcmp(boot.statusLabel,
                           m11TitleHandoff ? "TITLE START AVAILABLE" :
                                   expected[i].statusLabel) == 0,
                    "status label should match game startup path")) return 1;
        if (!expect(boot.detailLabel &&
                    strcmp(boot.detailLabel,
                           m11TitleHandoff ? "MENU AND CAPTURE PROOFS NOT READY" :
                                   expected[i].detailLabel) == 0,
                    "detail label should match game startup chain")) return 1;
        if (!expect(M12_StartupMenu_GetLaunchGate(&state, i, &gate) == 1,
                    "launch gate should build")) return 1;
        if (!expect(gate.canLaunch == 1,
                    "verified game data should allow a runtime launch attempt")) return 1;
        if (!expect(gate.rendererReady == 1 && gate.presentationReady == 1,
                    "ready game launch gate should expose renderer/presentation readiness")) return 1;
        if (!expect(gate.fullStartGraphicsReady == !m11TitleHandoff &&
                    gate.startupContractReady == !m11TitleHandoff &&
                    gate.packagedCaptureReady == !m11TitleHandoff,
                    "launch gate should expose only verified full-start capture readiness")) return 1;
        if (!expect(gate.boot.startupStepReadyCount ==
                        (m11TitleHandoff ? 3 : expected[i].stepCount),
                    "launch gate should carry boot receipt progress")) return 1;
        if (!expect(gate.blockedLabel &&
                    strcmp(gate.blockedLabel,
                           m11TitleHandoff ? "TITLE START AVAILABLE" :
                                   "READY TO LAUNCH") == 0,
                    "launch gate should distinguish M11 handoff from full readiness")) return 1;
        if (!expect(strcmp(M12_StartupMenu_GetEntryLaunchStatusLabel(&state, i),
                           m11TitleHandoff ? "TITLE START AVAILABLE" :
                                   "READY TO LAUNCH") == 0,
                    "ready game launch status label should come from launch gate")) return 1;
        if (!expect(strcmp(M12_StartupMenu_GetEntryLaunchDetailLabel(&state, i),
                              m11TitleHandoff ?
                                  "VERIFIED TITLE START; MENU AND CAPTURE STILL GATED" :
                                  expected[i].captureLabel) == 0,
                       "launch detail should describe title handoff or capture proof")) return 1;
    }
    if (!expect(strcmp(M12_StartupMenu_GetDataStatusValue(&state),
                       "TITLE START AVAILABLE: 5") == 0,
                "scan feedback should count title handoffs without claiming full startup readiness")) return 1;

    state.activatedIndex = 0;
    state.gameOptions[0].versionIndex = 1;
    state.assetStatus.versions[0][1].gameId = "dm1";
    state.assetStatus.versions[0][1].versionId = "synthetic-missing";
    state.assetStatus.versions[0][1].label = "Synthetic missing";
    state.assetStatus.versions[0][1].shortLabel = "MISS";
    state.assetStatus.versions[0][1].matched = 0;
    {
        M12_StartupBootReadiness boot;
        M12_StartupLaunchGate gate;
        if (!expect(M12_StartupMenu_GetBootReadiness(&state, 0, &boot) == 1,
                    "selected missing-version boot receipt should build")) return 1;
        if (!expect(boot.versionReady == 0 && boot.fullStartGraphicsReady == 0,
                    "raw boot receipt should report selected missing version")) return 1;
        if (!expect((boot.readyStepMask & M12_STARTUP_BOOT_STEP_DATA) != 0u &&
                    (boot.readyStepMask & M12_STARTUP_BOOT_STEP_VERSION) == 0u,
                    "raw boot receipt should expose data-ready/version-blocked mask")) return 1;
        if (!expect((boot.blockedStepMask & M12_STARTUP_BOOT_STEP_VERSION) != 0u &&
                    (boot.blockedStepMask & M12_STARTUP_BOOT_STEP_CAPTURE) != 0u,
                    "raw boot receipt should expose blocked version/capture proof bits")) return 1;
        if (!expect(boot.activeProofLabel &&
                    strcmp(boot.activeProofLabel, "SELECTED VERSION") == 0,
                    "raw boot receipt active proof should name selected version")) return 1;
        if (!expect(M12_StartupMenu_GetLaunchGate(&state, 0, &gate) == 1,
                    "auto-version launch gate should build")) return 1;
        if (!expect(gate.autoSelectedVersionIndex == 0,
                    "launch gate should find the first matched version by hash")) return 1;
        if (!expect(gate.canLaunch == 1 && gate.versionReady == 1,
                    "auto-version launch gate should allow verified data")) return 1;
        if (!expect(gate.fullStartGraphicsReady == 1 &&
                    gate.startupContractReady == 1 &&
                    gate.packagedCaptureReady == 1,
                    "auto-version launch gate should publish full-start capture readiness")) return 1;
        if (!expect(gate.boot.versionReady == 1 &&
                    gate.boot.fullStartGraphicsReady == 1 &&
                    gate.boot.startupContractReady == 1 &&
                    gate.boot.packagedCaptureReady == 1,
                    "auto-version launch gate should normalize full-start boot readiness")) return 1;
        if (!expect(gate.boot.startupStepReadyCount == gate.boot.startupStepCount,
                    "auto-version launch gate should complete startup progress")) return 1;
        if (!expect(gate.boot.readyStepMask == fullMask &&
                    gate.boot.blockedStepMask == 0u,
                    "auto-version launch gate should normalize startup proof masks")) return 1;
        intent = M12_StartupMenu_GetLaunchIntent(&state);
        if (!expect(intent.valid == 1 && intent.options.versionIndex == 0,
                    "launch intent should use the auto-selected matched version")) return 1;
    }

    /* AUTO must be resolved again at the final launch boundary. All three
     * games prefer matched FM Towns media, then recover PC/Amiga when that
     * match disappears. This exercises the M12 handoff without game bytes. */
    {
        static const char *const game_ids[] = {"dm1", "csb", "dm2"};
        static const char *const pc_ids[] = {"pc34-en", "", "pc-en"};
        static const char *const fmtowns_ids[] = {
            "fmtowns-en", "fmtowns-en", "fmtowns-ja"
        };
        size_t game;

        for (game = 0u; game < sizeof(game_ids) / sizeof(game_ids[0]); ++game) {
            int pc = pc_ids[game][0] != '\0'
                ? M12_AssetStatus_FindVersionIndex(game_ids[game], pc_ids[game])
                : M12_AssetStatus_FindVersionIndex("csb", "amiga31-en");
            int fmtowns = M12_AssetStatus_FindVersionIndex(game_ids[game],
                                                            fmtowns_ids[game]);
            if (!expect(pc >= 0 && fmtowns >= 0,
                        "the selected original-platform catalogue rows should exist")) return 1;
            state.activatedIndex = (int)game;
            state.gameOptions[game].architectureIndex = M12_ARCH_AUTO;
            state.gameOptions[game].versionIndex = pc;
            state.assetStatus.versions[game][pc].matched = 1;
            state.assetStatus.versions[game][fmtowns].matched = 1;
            intent = M12_StartupMenu_GetLaunchIntent(&state);
            if (!expect(intent.valid == 1 && intent.options.versionIndex == fmtowns,
                        "AUTO launch intent must prefer matched FM Towns media")) return 1;
            state.assetStatus.versions[game][fmtowns].matched = 0;
            intent = M12_StartupMenu_GetLaunchIntent(&state);
            if (!expect(intent.valid == 1 && intent.options.versionIndex == pc,
                        "AUTO launch intent must recover the original fallback route")) return 1;
        }
    }

    /* The architecture row is independent of the version row. A persisted
     * FM Towns selection beside a still-matched PC version must resolve only
     * to a matched Towns edition, or remain blocked if none exists. */
    {
        int pcVersion = M12_AssetStatus_FindVersionIndex("dm1", "pc34-en");
        int townsVersion = M12_AssetStatus_FindVersionIndex("dm1", "fmtowns-en");
        M12_StartupBootReadiness boot;
        M12_StartupLaunchGate gate;

        if (!expect(pcVersion >= 0 && townsVersion >= 0,
                    "DM1 PC and FM Towns catalog rows should exist")) return 1;
        state.activatedIndex = 0;
        state.entries[0].available = 1;
        state.assetStatus.dm1Available = 1;
        state.assetStatus.versions[0][pcVersion].matched = 1;
        state.assetStatus.versions[0][townsVersion].matched = 1;
        state.gameOptions[0].architectureIndex = M12_ARCH_FM_TOWNS;
        state.gameOptions[0].versionIndex = pcVersion;

        if (!expect(M12_StartupMenu_GetBootReadiness(&state, 0, &boot) == 1 &&
                        boot.versionReady == 0,
                    "matched version from a different explicit platform is not selected-ready")) return 1;
        if (!expect(M12_StartupMenu_GetLaunchGate(&state, 0, &gate) == 1 &&
                        gate.canLaunch == 1 &&
                        gate.autoSelectedVersionIndex == townsVersion,
                    "launch gate recovers a stale version only within the explicit platform")) return 1;
        intent = M12_StartupMenu_GetLaunchIntent(&state);
        if (!expect(intent.valid == 1 &&
                        intent.options.architectureIndex == M12_ARCH_FM_TOWNS &&
                        intent.options.versionIndex == townsVersion,
                    "launch intent binds the matching FM Towns version")) return 1;
        state.view = M12_MENU_VIEW_GAME_OPTIONS;
        state.gameCardFlowStage = 2;
        state.gameOptSelectedRow = M12_GAME_OPT_ROW_COUNT;
        M12_StartupMenu_HandleInput(&state, M12_MENU_INPUT_ACCEPT);
        if (!expect(state.launchRequested == 1 &&
                        state.gameOptions[0].versionIndex == townsVersion,
                    "menu launch repairs the version row to the chosen platform")) return 1;

        state.assetStatus.versions[0][townsVersion].matched = 0;
        if (!expect(M12_StartupMenu_GetLaunchGate(&state, 0, &gate) == 1 &&
                        gate.canLaunch == 0 &&
                        gate.autoSelectedVersionIndex < 0,
                    "explicit platform with no matched edition remains blocked")) return 1;
        intent = M12_StartupMenu_GetLaunchIntent(&state);
        if (!expect(intent.valid == 0,
                    "launch intent refuses to substitute a matched other-platform edition")) return 1;
    }

    /* Preservation-only matches must not escape through a stale AUTO row.
     * DM2 PC-98 media can be hash-recognized, but Firestaff has no launch
     * route for that architecture. */
    {
        int pc98Version =
            M12_AssetStatus_FindVersionIndex("dm2", "pc98-ja-demo");
        size_t versionIndex;
        M12_StartupBootReadiness boot;
        M12_StartupLaunchGate gate;

        if (!expect(pc98Version >= 0,
                    "DM2 PC-98 preservation catalog row should exist")) return 1;
        for (versionIndex = 0U;
             versionIndex < M12_AssetStatus_GetVersionCount("dm2");
             ++versionIndex) {
            state.assetStatus.versions[2][versionIndex].matched = 0;
        }
        state.activatedIndex = 2;
        state.entries[2].available = 1;
        state.assetStatus.dm2Available = 1;
        state.assetStatus.versions[2][pc98Version].matched = 1;
        state.gameOptions[2].architectureIndex = M12_ARCH_AUTO;
        state.gameOptions[2].versionIndex = pc98Version;

        if (!expect(M12_AssetStatus_GameAvailable(&state.assetStatus, "dm2") == 0,
                    "preservation-only match cannot mark the DM2 game card available")) return 1;

        if (!expect(M12_StartupMenu_GetBootReadiness(&state, 2, &boot) == 1 &&
                        boot.versionReady == 0,
                    "unsupported preservation match is not AUTO-ready")) return 1;
        if (!expect(M12_StartupMenu_GetLaunchGate(&state, 2, &gate) == 1 &&
                        gate.canLaunch == 0 &&
                        gate.autoSelectedVersionIndex < 0,
                    "AUTO launch gate blocks when only unsupported preservation media matches")) return 1;
        intent = M12_StartupMenu_GetLaunchIntent(&state);
        if (!expect(intent.valid == 0,
                    "AUTO launch intent refuses an unsupported matched preservation row")) return 1;

        state.gameOptions[2].architectureIndex = M12_ARCH_PC98;
        if (!expect(M12_StartupMenu_GetBootReadiness(&state, 2, &boot) == 1 &&
                        boot.versionReady == 0,
                    "explicit PC-98 preservation selection is not version-ready")) return 1;
        if (!expect(M12_StartupMenu_GetLaunchGate(&state, 2, &gate) == 1 &&
                        gate.canLaunch == 0,
                    "explicit PC-98 preservation selection is blocked at launch gate")) return 1;
        intent = M12_StartupMenu_GetLaunchIntent(&state);
        if (!expect(intent.valid == 0,
                    "explicit PC-98 preservation row cannot produce a launch intent")) return 1;
    }

    state.settings.rendererBackendIndex = M12_RENDERER_BACKEND_OPENGL;
    if (!expect(M12_StartupMenu_RendererBackendAvailable(
                    state.settings.rendererBackendIndex) == 0,
                "test renderer backend should be unavailable")) return 1;
    if (!expect(strcmp(M12_StartupMenu_GetDataStatusValue(&state), "FILES FOUND") == 0,
                "scan feedback should not call data-only games ready when launch gate blocks")) return 1;

    /* A V2.2 choice without a reviewed, game-owned finished-real art pack
     * must use the same V2.1 fallback as direct CLI launches. */
    state.settings.rendererBackendIndex = M12_RENDERER_BACKEND_SOFTWARE;
    for (i = 0; i < M12_CONFIG_GAME_COUNT; ++i) {
        M12_StartupLaunchGate gate;
        mark_game_ready(&state, i, expected[i].gameId);
        state.gameOptions[i].presentationModeIndex =
            M12_PRESENTATION_V22_MODERN;
        state.activatedIndex = i;
        if (strcmp(expected[i].gameId, "theron") == 0) {
            snprintf(state.assetStatus.versions[i][0].matchedPath,
                     sizeof(state.assetStatus.versions[i][0].matchedPath),
                     "test-media.zip::TRACK02.IMG");
        }
        if (!expect(M12_StartupMenu_GetLaunchGate(&state, i, &gate) == 1,
                    "V2.2 launch gate should build for every game")) return 1;
        if (strcmp(expected[i].gameId, "theron") == 0) {
            /* Theron presents its own raster in Modern and needs no art. */
            if (!expect(gate.presentationReady == 1 && gate.canLaunch == 1 &&
                            gate.resolvedPresentationMode == M12_PRESENTATION_V22_MODERN &&
                            gate.presentationFallback == 0,
                        "Theron keeps Modern")) return 1;
            continue;
        }
        if (!expect(gate.presentationReady == 1 && gate.canLaunch == 1 &&
                        gate.requestedPresentationMode == M12_PRESENTATION_V22_MODERN &&
                        gate.resolvedPresentationMode == M12_PRESENTATION_V21_UPSCALED &&
                        gate.presentationFallback == 1,
                    "V2.2 without reviewed real art must keep every game launchable through V2.1")) return 1;
        intent = M12_StartupMenu_GetLaunchIntent(&state);
        if (!expect(intent.valid == 1 &&
                        intent.presentationMode == M12_PRESENTATION_V21_UPSCALED &&
                        intent.options.presentationModeIndex ==
                            M12_PRESENTATION_V21_UPSCALED,
                    "every game launch intent must carry the resolved V2.1 fallback")) return 1;
        if (strcmp(expected[i].gameId, "dm2") == 0) {
            /* DM2 only needs the host's 3D renderer. */
            M12_StartupMenu_SetDm2ModernAvailable(1);
            (void)M12_StartupMenu_GetLaunchGate(&state, i, &gate);
            intent = M12_StartupMenu_GetLaunchIntent(&state);
            M12_StartupMenu_SetDm2ModernAvailable(0);
            if (!expect(gate.presentationReady == 1 && gate.presentationFallback == 0 &&
                            gate.resolvedPresentationMode == M12_PRESENTATION_V22_MODERN &&
                            intent.presentationMode == M12_PRESENTATION_V22_MODERN,
                        "DM2 keeps Modern when the host can draw it in 3D")) return 1;
        }
    }

    puts("ok: all game launcher boot-readiness receipts expose full-start progress and labels");
    return 0;
}
