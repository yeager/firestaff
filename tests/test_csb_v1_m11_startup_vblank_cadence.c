/* CSB preserves source cadence, with an explicit visible hold for CHAOS zoom. */

#include "m11_game_view.h"
#include "csb_v1_boot.h"
#include "../src/engine/m11_csb_atari_st_title.h"
#include "csb_v1_startup_real_asset_receipt.h"
#include "firestaff/csb/v1/startup_sequence_pc34_compat.h"
#include "dm2_v1_boot.h"
#include "dm1_v1_vblank_timing.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures = 0;

static uint32_t fnv1a(const unsigned char* bytes, int count) {
    uint32_t hash = 2166136261u;
    int index;
    for (index = 0; index < count; ++index) {
        hash ^= bytes[index];
        hash *= 16777619u;
    }
    return hash ? hash : 1u;
}

static void expect_interval(uint32_t actual, uint32_t expected,
                            const char* label) {
    if (actual != expected) {
        fprintf(stderr, "FAIL: %s: expected %u, got %u\n", label,
                (unsigned int)expected, (unsigned int)actual);
        ++failures;
    }
}

/* A game-disk title owns the C001 clock even when no utility animation
 * is bound. This exercises the public idle path with a synthetic session;
 * original-media decoding and palette admission are tested separately. */
static void test_csb_atari_game_title(int variant)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    CSB_V1_StartupRuntimeAssetSession_PC34 *session =
        calloc(1, sizeof(*session));
    int frame;
    if (!view || !profile || !session) {
        fprintf(stderr, "FAIL: allocate CSB Atari title fixture\n");
        ++failures;
        free(session);
        free(profile);
        free(view);
        return;
    }
    profile->variant_id = variant;
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    view->csbStartupRuntimeAssetSession = session;
    view->csbStartupExpectedPackageIdentity = 1u;
    session->csbStartupPackageIdentity = 1u;
    view->csbState.startup_title_active = 1;
    view->csbState.startup_entrance_active = 1;
    view->csbState.startup_title_source_step =
        (int)csb_v1_startup_title_source_step_for_frame_pc34(0);
    for (frame = 0; frame < M11_CSB_ST_TITLE_TICKS; ++frame) {
        if (!view->csbState.startup_title_active ||
            view->csbState.startup_title_frame != frame ||
            M11_GameView_GetPresentationSpecialPalette(view) != -1) {
            fprintf(stderr, "FAIL: CSB Atari native title tick %d\n", frame);
            ++failures;
            break;
        }
        (void)M11_GameView_AdvanceIdleTick(view);
    }
    if (view->csbState.startup_title_active ||
        !view->csbState.startup_entrance_active ||
        view->csbState.startup_entrance_source_step !=
            csb_v1_startup_entrance_wait_stage_pc34()) {
        fprintf(stderr, "FAIL: CSB Atari C001 did not hand off to Entrance\n");
        ++failures;
    }
    free(session);
    free(profile);
    free(view);
}

static void test_csb_st_title_source(void)
{
    static unsigned char source[320 * 200], raster[320 * 200];
    source[137 * 320] = 15;
    source[0] = 3;
    source[3 * 320 + 3] = 3;
    source[3 * 320 + 23] = 6;
    source[80 * 320] = 12;
    if (m11_csb_st_title_color(7, 0) != 0x002 ||
        m11_csb_st_title_color(15, 15) != 0x777 ||
        m11_csb_st_title_color(23, 15) != 0x002 ||
        m11_csb_st_title_color(31, 3) != 0x541 ||
        m11_csb_st_title_color(59, 10) != 0 ||
        m11_csb_st_title_color(59, 12) != 0x700 ||
        m11_csb_st_title_color(61, 12) != 0x600 ||
        m11_csb_st_title_color(68, 12) != 0) {
        fprintf(stderr, "FAIL: ST F0436 palette boundaries\n");
        ++failures;
    }
    m11_csb_st_title_raster(8, source, raster);
    if (raster[90 * 320] != 15 || raster[0] != 0) {
        fprintf(stderr, "FAIL: ST C424 presents\n"); ++failures;
    }
    m11_csb_st_title_raster(32, source, raster);
    if (raster[74 * 320 + 136] != 3 ||
        raster[74 * 320 + 139] != 6 || raster[0] != 0) {
        fprintf(stderr, "FAIL: ST first C425 48x12\n"); ++failures;
    }
    m11_csb_st_title_raster(49, source, raster);
    if (raster[40 * 320] != 3) {
        fprintf(stderr, "FAIL: ST final C425 320x80\n"); ++failures;
    }
    m11_csb_st_title_raster(52, source, raster);
    if (raster[118 * 320] != 12 || raster[40 * 320] != 3) {
        fprintf(stderr, "FAIL: ST C426 overlay\n"); ++failures;
    }
}

int main(void) {
    test_csb_st_title_source();
    M11_GameViewState view;
    unsigned char swoosh[9078];
    int index;

    memset(&view, 0, sizeof(view));
    expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 200u,
                    "ordinary gameplay keeps the 200 ms source tick");
    expect_interval(M11_GameView_IdleTickIntervalMs(&view, 200), 100u,
                    "ordinary gameplay still follows speed multiplier");

    /* COMMAND.C:2347: nothing but one clock callback between ticks asleep. */
    strcpy(view.sourceId, "dm1");
    view.sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
    view.resting = 1;
    expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 20u,
                    "DM1 Atari ST sleeps one tick a PAL blank");
    view.vblankTiming.pc34PitInputWait = 1;
    expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 55u,
                    "DM1 PC sleeps one tick a PIT callback");
    view.resting = 0;
    expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 220u,
                    "DM1 PC awake waits four PIT callbacks");
    static int campaign[65536]; /* only its presence and phase are asked */
    memset(campaign, 1, sizeof(campaign));
    view.theronCampaign = campaign;
    expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 267u,
                    "Theron's Quest awake waits sixteen screen refreshes");
    view.resting = 1;
    expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 33u,
                    "Theron's Quest sleeps one tick in two refreshes");
    memset(&view, 0, sizeof(view));

    strcpy(view.sourceId, "dm1");
    view.assetLoader.dm1Amiga36 = 1;
    DM1_V1_VBlankTiming_Init(&view.vblankTiming);
    DM1_V1_VBlankTiming_ConfigureAmiga36(&view.vblankTiming);
    expect_interval(view.vblankTiming.vblankPeriodMs, 20u,
                    "DM1 Amiga 3.6 uses the PAL 50 Hz source period");
    expect_interval((uint32_t)view.vblankTiming.maxVBlankCount, 12u,
                    "DM1 Amiga 3.6 waits for the source's twelve VBlanks");
    expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 240u,
                    "DM1 Amiga 3.6 gameplay advances every 240 ms");
    expect_interval(M11_GameView_IdleTickIntervalMs(&view, 200), 120u,
                    "DM1 Amiga 3.6 speed setting scales its source cadence");
    if (DM1_V1_VBlankTiming_Update(&view.vblankTiming, 239u)) {
        fprintf(stderr, "FAIL: Amiga 3.6 tick fired before twelve PAL VBlanks\n");
        ++failures;
    }
    if (!DM1_V1_VBlankTiming_Update(&view.vblankTiming, 1u) ||
        view.vblankTiming.vblankCount != 12) {
        fprintf(stderr, "FAIL: Amiga 3.6 tick did not fire on its twelfth PAL VBlank\n");
        ++failures;
    }
    memset(&view, 0, sizeof(view));
    strcpy(view.sourceId, "dm1");
    DM1_V1_VBlankTiming_Init(&view.vblankTiming);
    DM1_V1_VBlankTiming_ConfigurePc34(&view.vblankTiming);
    expect_interval(view.vblankTiming.vblankPeriodMs, 20u,
                    "DM1 PC34 preserves the source display VBlank cadence");
    expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 220u,
                    "DM1 PC34 gates gameplay on four 55 ms PIT callbacks");
    expect_interval(M11_GameView_IdleTickIntervalMs(&view, 200), 110u,
                    "DM1 PC34 speed setting scales its source cadence");
    if (DM1_V1_VBlankTiming_Update(&view.vblankTiming, 219u) ||
        view.vblankTiming.vblankCount != 9 ||
        view.vblankTiming.platformTiming.source_tick != 10u) {
        fprintf(stderr,
                "FAIL: PC34 input wait must use three counts per PIT callback while E0017 stays at 20 ms\n");
        ++failures;
    }
    if (!DM1_V1_VBlankTiming_Update(&view.vblankTiming, 1u) ||
        view.vblankTiming.vblankCount != 12 ||
        view.vblankTiming.platformTiming.source_tick != 11u) {
        fprintf(stderr,
                "FAIL: PC34 input wait must stop on callback four without changing E0017 cadence\n");
        ++failures;
    }
    DM1_V1_VBlankTiming_ResetForNewTick(&view.vblankTiming);
    if (DM1_V1_VBlankTiming_Update(&view.vblankTiming, 54u) ||
        view.vblankTiming.vblankCount != 0) {
        fprintf(stderr, "FAIL: PC34 input counter must reset while PIT phase continues\n");
        ++failures;
    }
    if (DM1_V1_VBlankTiming_Update(&view.vblankTiming, 1u) ||
        view.vblankTiming.vblankCount != 3) {
        fprintf(stderr, "FAIL: PC34 next tick must begin with PIT callback count three\n");
        ++failures;
    }
    memset(&view, 0, sizeof(view));
    expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 200u,
                    "non-Amiga 3.6 gameplay retains its source tick");

    view.sourceKind = M11_GAME_SOURCE_DM2_BOOT;
    view.dm2State.startup_menu_active = 1;
    if (M11_GameView_DropsIdleCatchupForStartup(&view)) {
        fprintf(stderr, "FAIL: DM2 startup must retain elapsed source-media ticks\n");
        ++failures;
    }
    expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 16u,
                    "DM2 startup wakes for original media clocks");
    expect_interval(M11_GameView_IdleTickIntervalMs(&view, 400), 16u,
                    "DM2 startup ignores gameplay speed multiplier");
    view.dm2FmtownsTitleBound = 1;
    if (M11_GameView_DropsIdleCatchupForStartup(&view)) {
        fprintf(stderr, "FAIL: DM2 Towns timed title must retain host-time debt\n");
        ++failures;
    }
    view.dm2FmtownsTitleBound = 0;
    {
        DM2_V1_BootProfile profile;
        memset(&profile, 0, sizeof(profile));
        profile.platform = DM2_PLATFORM_AMIGA_EN;
        view.dm2BootProfile = &profile;
        view.dm2FmtownsTitleBound = 1;
        expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 20u,
                        "DM2 Amiga title uses the source 50 Hz VBlank cadence");
        if (M11_GameView_DropsIdleCatchupForStartup(&view)) {
            fprintf(stderr, "FAIL: DM2 Amiga title must retain host-time debt\n");
            ++failures;
        }
        view.dm2FmtownsTitleBound = 0;
        view.dm2BootProfile = NULL;
    }
    view.dm2State.startup_menu_active = 0;
    if (M11_GameView_DropsIdleCatchupForStartup(&view)) {
        fprintf(stderr, "FAIL: inactive DM2 startup must retain normal catch-up\n");
        ++failures;
    }
    expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 200u,
                    "DM2 runtime returns to ordinary gameplay cadence");

    view.sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    {
        CSB_V1_BootProfile profile;
        const CSB_V1_VariantId variants[] = {
            CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_ST21_EN
        };
        memset(&profile, 0, sizeof(profile));
        view.csbBootProfile = &profile;
        for (size_t i = 0; i < sizeof(variants) / sizeof(variants[0]); ++i) {
            profile.variant_id = variants[i];
            expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100),
                            220u, "CSB Atari ST waits eleven PAL blanks");
            expect_interval(M11_GameView_IdleTickIntervalMs(&view, 200),
                            110u, "CSB Atari ST scales idle wait with speed");
        }
        {
            const CSB_V1_VariantId amiga[] = {
                CSB_V1_VARIANT_AMIGA31_EN, CSB_V1_VARIANT_AMIGA31_MULTI,
                CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_AMIGA35_MULTI
            };
            for (size_t i = 0; i < sizeof(amiga) / sizeof(amiga[0]); ++i) {
                profile.variant_id = amiga[i];
                expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100),
                                260u, "CSB Amiga waits thirteen PAL blanks");
                expect_interval(M11_GameView_IdleTickIntervalMs(&view, 200),
                                130u, "CSB Amiga scales its source wait");
            }
        }
        view.csbBootProfile = NULL;
    }
    view.csbState.startup_title_active = 1;
    view.csbState.startup_title_source_step = 1;
    view.csbState.startup_title_frame = 0;
    if (M11_GameView_DropsIdleCatchupForStartup(&view)) {
        fprintf(stderr, "FAIL: CSB title must retain source-clock debt across host presents\n");
        ++failures;
    }
    expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100),
                    DM1_V1_VGA_VBLANK_MS,
                    "CSB PRESENTS keeps its PC34 source cadence");

    view.csbState.startup_title_source_step = 2;
    view.csbState.startup_title_frame = 60;
    expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100),
                    DM1_V1_VGA_VBLANK_MS,
                    "CSB first CHAOS zoom raster advances at one VGA VBlank");

    view.csbState.startup_title_source_step = 21;
    view.csbState.startup_title_frame = 79;
    expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100),
                    DM1_V1_VGA_VBLANK_MS,
                    "CSB final CHAOS zoom raster advances at one VGA VBlank");

    view.csbState.startup_title_frame = 80;
    expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100),
                    DM1_V1_VGA_VBLANK_MS,
                    "CSB source Delay(20) remains on the VGA VBlank clock");

    view.csbState.startup_title_source_step = 22;
    view.csbState.startup_title_frame = 100;
    expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100),
                    DM1_V1_VGA_VBLANK_MS,
                    "CSB STRIKES BACK keeps TITLE.C's two-VBlank hold");

    view.csbState.startup_title_active = 0;
    view.csbState.startup_entrance_active = 1;
    if (M11_GameView_DropsIdleCatchupForStartup(&view)) {
        fprintf(stderr, "FAIL: CSB entrance must retain source-clock debt across host presents\n");
        ++failures;
    }
    expect_interval(M11_GameView_IdleTickIntervalMs(&view, 400),
                    DM1_V1_VGA_VBLANK_MS,
                    "CSB entrance startup does not inherit QoL game speed");

    {
        CSB_V1_BootProfile profile;
        memset(&profile, 0, sizeof(profile));
        profile.tick_ms = 61u;
        view.csbBootProfile = &profile;
        view.csbState.startup_title_active = 1;
        view.csbState.startup_entrance_active = 0;
        view.csbState.startup_title_source_step = 2;
        view.csbState.startup_title_frame = 60;
        expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100),
                        DM1_V1_VGA_VBLANK_MS,
                        "CSB CHAOS hold ignores gameplay tick cadence");
        view.csbState.startup_title_active = 0;
        view.csbState.startup_entrance_active = 1;
        view.csbState.startup_title_source_step = 0;
        expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100),
                        DM1_V1_VGA_VBLANK_MS,
                        "CSB entrance ignores gameplay tick cadence");
        profile.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
        view.csbState.startup_title_active = 0;
        view.csbState.startup_entrance_active = 0;
        expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 166u,
                        "FM Towns gameplay uses ten Timer-A periods");
        expect_interval(M11_GameView_IdleTickIntervalMs(&view, 200), 83u,
                        "FM Towns gameplay follows speed settings");
        profile.variant_id = CSB_V1_VARIANT_FMTOWNS_JA;
        expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 166u,
                        "Japanese FM Towns gameplay uses the same Timer A");
        /* COMMAND.C:2347: no wait beyond the first callback while asleep. */
        profile.runtime.csbwin_party_sleeping = 1;
        expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 17u,
                        "FM Towns sleeps one tick a Timer-A period");
        profile.variant_id = CSB_V1_VARIANT_ST21_EN;
        expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 40u,
                        "Atari ST sleeps one tick in two PAL blanks");
        expect_interval(M11_GameView_IdleTickIntervalMs(&view, 200), 20u,
                        "sleep follows speed settings");
        profile.variant_id = CSB_V1_VARIANT_AMIGA35_EN;
        expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 40u,
                        "Amiga sleeps one tick in two PAL blanks");
        profile.runtime.csbwin_party_sleeping = 0;
        expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 260u,
                        "Amiga awake waits thirteen PAL blanks");
        profile.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
        view.csbState.startup_title_active = 1;
        view.csbState.startup_entrance_active = 0;
        view.csbFmtownsTitleBound = 1;
        expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 16u,
                        "FM Towns title wakes for its Timer-A accumulator");
        view.csbFmtownsTitleBound = 0;
        view.csbFmtownsSwitchBound = 1;
        expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 16u,
                        "FM Towns SWITCHTW wakes for its source VBlanks");
        expect_interval(M11_GameView_IdleTickIntervalMs(&view, 400), 16u,
                        "FM Towns SWITCHTW ignores gameplay speed");
        profile.variant_id = CSB_V1_VARIANT_FMTOWNS_JA;
        expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 16u,
                        "Japanese SWITCHTW wakes for its source VBlanks");
        profile.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
        view.csbFmtownsSwitchBound = 0;
        view.csbFmtownsTitleBound = 1;
        view.csbState.startup_title_active = 0;
        view.csbFmtownsEndingActive = 1;
        expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 16u,
                        "FM Towns ending wakes for its Timer-A accumulator");
        view.csbFmtownsEndingActive = 0;
        view.csbState.startup_title_active = 1;
        profile.variant_id = CSB_V1_VARIANT_AMIGA35_EN;
        expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 20u,
                        "Amiga startup follows the source 50 Hz VBlank cadence");
        view.csbState.startup_title_active = 0;
        view.csbAmigaEndaActive = 1;
        expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 20u,
                        "CSB Amiga ending follows the source 50 Hz VBlank cadence");
        if (M11_GameView_DropsIdleCatchupForStartup(&view)) {
            fprintf(stderr, "FAIL: CSB Amiga ending must retain PAL clock debt\n");
            ++failures;
        }
        /* Match the host loop's accumulator at 30, 60 and 120 Hz.
         * Discarding the remainder after a present slows a 50 Hz stream. */
        for (index = 30; index <= 120; index *= 2) {
            uint32_t debt = 0u, ticks = 0u, elapsed = 0u;
            int present;
            for (present = 1; present <= index; ++present) {
                uint32_t now = (uint32_t)(present * 1000 / index);
                debt += now - elapsed;
                elapsed = now;
                while (debt >= 20u) {
                    debt -= 20u;
                    ++ticks;
                    if (M11_GameView_DropsIdleCatchupForStartup(&view)) {
                        debt = 0u;
                        break;
                    }
                }
            }
            expect_interval(ticks, 50u, "CSB Amiga ending preserves one second of PAL ticks");
        }
        view.csbAmigaEndaActive = 0;
        if (M11_GameView_DropsIdleCatchupForStartup(&view)) {
            fprintf(stderr, "FAIL: inactive CSB Amiga ending must catch up normally\n");
            ++failures;
        }
        view.csbState.startup_title_active = 1;
        profile.variant_id = CSB_V1_VARIANT_ST20_EN;
        expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 20u,
                        "Atari ST startup follows the source 50 Hz VBlank cadence");
        if (M11_GameView_DropsIdleCatchupForStartup(&view)) {
            fprintf(stderr, "FAIL: Atari CSB title must retain PAL clock debt\n");
            ++failures;
        }
        view.csbState.startup_title_active = 0;
        view.csbState.startup_entrance_active = 1;
        expect_interval(M11_GameView_IdleTickIntervalMs(&view, 400), 20u,
                        "Atari ST Entrance keeps the source cadence at every game speed");
        view.csbState.startup_entrance_opening_active = 1;
        view.csbState.startup_entrance_opening_step = 1;
        expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 260u,
                        "Atari ST door copy uses the measured ST 2.1 step interval");
        expect_interval(M11_GameView_IdleTickIntervalMs(&view, 400), 260u,
                        "Atari ST door opening ignores gameplay speed");
        profile.variant_id = CSB_V1_VARIANT_ST21_EN;
        expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 260u,
                        "Atari ST 2.1 uses the same opening presentation interval");
        view.csbState.startup_entrance_opening_step = 31;
        expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 140u,
                        "Atari ST doors go faster as less of them is left");
        view.csbState.startup_entrance_opening_active = 0;
        expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 20u,
                        "Atari ST returns to PAL VBlank after door opening");
        view.csbFmtownsTitleBound = 0;
        view.csbState.startup_title_active = 0;
        view.csbBootProfile = NULL;
    }

    view.csbState.startup_entrance_active = 0;
    if (M11_GameView_DropsIdleCatchupForStartup(&view)) {
        fprintf(stderr, "FAIL: CSB runtime must retain normal catch-up behavior\n");
        ++failures;
    }
    expect_interval(M11_GameView_IdleTickIntervalMs(&view, 100), 200u,
                    "CSB runtime returns to ordinary gameplay cadence");

    for (index = 0; index < (int)sizeof(swoosh); ++index) {
        swoosh[index] = (unsigned char)((index * 13 + 7) & 0xff);
    }
    if (!M11_GameView_SetCsbStartupSwooshSource(
            &view, swoosh, (int)sizeof(swoosh), fnv1a(swoosh,
                                                       (int)sizeof(swoosh))) ||
        !view.csbStartupSwooshBytesBound ||
        view.csbStartupSwooshHash != fnv1a(swoosh, (int)sizeof(swoosh))) {
        fprintf(stderr, "FAIL: authenticated raw CSB swoosh binds to M11\n");
        ++failures;
    }
    swoosh[0] ^= 1u;
    if (M11_GameView_SetCsbStartupSwooshSource(
            &view, swoosh, (int)sizeof(swoosh),
            view.csbStartupSwooshHash) || view.csbStartupSwooshBytesBound) {
        fprintf(stderr, "FAIL: changed CSB source must clear M11 binding\n");
        ++failures;
    }

    test_csb_atari_game_title(CSB_V1_VARIANT_ST20_EN);
    test_csb_atari_game_title(CSB_V1_VARIANT_ST21_EN);
    if (failures != 0) return 1;
    puts("csb startup VBlank cadence tests passed");
    return 0;
}
