#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "m11_game_view.h"
#include "csb_v1_boot.h"
#include "dm1_v1_mouse_routes_pc34_compat.h"

int main(void)
{
    M11_GameViewState *s = calloc(1, sizeof(*s));
    CSB_V1_BootProfile *p = calloc(1, sizeof(*p));
    int failures = 0;
    if (!s || !p) return 2;
    for (int language = 0; language < 2; ++language) {
        /* Each edition starts with a fresh host session. */
        memset(s, 0, sizeof(*s));
        memset(p, 0, sizeof(*p));
        p->variant_id = language ? CSB_V1_VARIANT_FMTOWNS_JA : CSB_V1_VARIANT_FMTOWNS_EN;
        s->active = 1;
        s->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
        s->csbBootProfile = p;
        s->csbStartupExpectedPackageIdentity = 1;
        s->csbState.startup_entrance_active = 1;
        s->csbState.startup_entrance_opening_active = 1;
        s->csbState.startup_entrance_opening_step = 0;
        s->csbState.startup_entrance_opening_delay_ticks = 20;
        s->csbState.startup_entrance_dismissed = 0;
        s->csbFmtownsTimerAAccumulatorUs = 0;
        s->csbFmtownsCreditsVblankPhase = 0u;
        s->csbFmtownsFrameTimerARemaining = 0;
        s->csbFmtownsEntranceFinalFrame = 0;
        if (M11_GameView_IdleTickIntervalMs(s, 100) != 16u) ++failures;
        int finished = 0;
        for (unsigned int host = 1; host <= 125; ++host) {
            /* F0022 waits 20 video VSYNCs. Once F0438 starts, its
             * three-tick deadlines belong to the separate Timer A. */
            unsigned int video = host * 16000u * 60u / 1000000u;
            unsigned int first_host = (20u * 1000000u + 959999u) / 960000u;
            unsigned int source = host < first_host ? 0u :
                (host - first_host) * 16000u / 16632u;
            int expected = video < 20u ? 0 :
                source >= 90u ? 31 : 1 + (int)(source / 3u);
            (void)M11_GameView_AdvanceIdleTick(s);
            if (video >= 20u && source >= 93u) {
                if (s->csbState.startup_entrance_opening_active ||
                    s->csbState.startup_entrance_active) ++failures;
                finished = 1;
                break;
            }
            if (!s->csbState.startup_entrance_opening_active ||
                s->csbState.startup_entrance_opening_step != expected ||
                s->csbFmtownsEntranceFinalFrame != 0)
                ++failures;
        }
        if (!finished) ++failures;
        /* Isolate the credits clock from the terminal startup handoff, which
         * can deactivate the synthetic host when no media session is bound. */
        s->active = 1;
        s->csbState.startup_entrance_active = 1;
        /* F0442 drains input until the C203 initiating LEFT is released.
         * Holding it must neither expire nor dismiss the credits. */
        s->csbState.startup_entrance_credits_active = 1;
        s->csbState.startup_entrance_credits_remaining_ticks = 1800;
        s->csbFmtownsCreditsVblankPhase = 0u;
        s->csbFmtownsCreditsInputPending = -1;
        (void)M11_GameView_HandleInput(s, M12_MENU_INPUT_ACCEPT);
        (void)M11_GameView_HandlePointerButton(s, 0, 0, DM1_V1_MOUSE_MASK_RIGHT_PC34);
        (void)M11_GameView_AdvanceIdleTick(s);
        if (!s->csbState.startup_entrance_credits_active ||
            s->csbState.startup_entrance_credits_remaining_ticks != 1800 ||
            s->csbFmtownsCreditsInputPending != -1) ++failures;
        (void)M11_GameView_HandlePointerButtonRelease(s, 0, 0,
            DM1_V1_MOUSE_MASK_LEFT_PC34);
        if (s->csbFmtownsCreditsInputPending != 0) ++failures;
        (void)M11_GameView_AdvanceIdleTick(s);
        (void)M11_GameView_AdvanceIdleTick(s);
        if (!s->csbState.startup_entrance_credits_active ||
            s->csbState.startup_entrance_credits_remaining_ticks >= 1800) ++failures;
        /* F0442 uses 1800 video blanks, or input sampled after a blank.
         * The independent Timer-A phase must remain untouched. */
        s->csbState.startup_entrance_active = 1;
        s->csbState.startup_entrance_credits_active = 1;
        s->csbState.startup_entrance_credits_remaining_ticks = 1800;
        s->csbFmtownsCreditsVblankPhase = 0u;
        s->csbFmtownsCreditsInputPending = 0;
        s->csbFmtownsTimerAAccumulatorUs = 123u;
        for (unsigned int host = 1; host <= 1875; ++host) {
            (void)M11_GameView_AdvanceIdleTick(s);
            unsigned int blanks = host * 16000u * 60u / 1000000u;
            if (s->csbState.startup_entrance_credits_remaining_ticks !=
                (int)(1800u - blanks)) ++failures;
            if (!!s->csbState.startup_entrance_credits_active != (host < 1875u))
                ++failures;
            if (s->csbFmtownsTimerAAccumulatorUs != 123u) ++failures;
        }
        s->csbState.startup_entrance_credits_active = 1;
        s->csbState.startup_entrance_credits_remaining_ticks = 1800;
        s->csbFmtownsCreditsVblankPhase = 0u;
        (void)M11_GameView_HandleInput(s, M12_MENU_INPUT_ACCEPT);
        if (!s->csbState.startup_entrance_credits_active ||
            !s->csbFmtownsCreditsInputPending) ++failures;
        (void)M11_GameView_AdvanceIdleTick(s);
        if (!s->csbState.startup_entrance_credits_active) ++failures;
        (void)M11_GameView_AdvanceIdleTick(s);
        if (s->csbState.startup_entrance_credits_active ||
            s->csbFmtownsCreditsInputPending) ++failures;
    }
    /* F2262 remains installed after F2275 returns, even if CDDA is paused.
     * Drive the shared elapsed-time owner with no title animation bound. */
    s->csbFmtownsTitleBound = 0;
    s->csbFmtownsCddaFade.volume = 100;
    s->csbFmtownsCddaFade.active = 1;
    s->csbFmtownsCddaFadeAccumulatorUs = 0;
    s->csbFmtownsCddaPaused = 1;
    s->pauseReasons = 0;
    (void)M11_GameView_TickSessionTimerMs(s, 16);
    if (s->csbFmtownsCddaFade.volume != 100) ++failures;
    (void)M11_GameView_TickSessionTimerMs(s, 1);
    if (s->csbFmtownsCddaFade.volume != 99 ||
        s->csbFmtownsCddaFadeAccumulatorUs != 368) ++failures;
    s->pauseReasons = M11_GAME_PAUSE_REASON_FOCUS;
    (void)M11_GameView_TickSessionTimerMs(s, 1000);
    if (s->csbFmtownsCddaFade.volume != 99) ++failures;
    s->pauseReasons = 0;
    (void)M11_GameView_TickSessionTimerMs(s, 10000);
    if (s->csbFmtownsCddaFade.volume != 0 ||
        s->csbFmtownsCddaFade.active) ++failures;
    /* CEDT008.C F7074 waits five VBlanks after the inverted OK.
     * Elapsed time, including fractional blanks, owns this wait. */
    s->csbFmtownsUtilityBound = 1;
    s->csbFmtownsUtilityJapaneseActive = 1;
    s->csbFmtownsUtilityCsbDialogStage = 4;
    s->csbFmtownsUtilityAckVblanksRemaining = 5u;
    s->csbFmtownsUtilityAckVblankPhase = 0u;
    (void)M11_GameView_TickSessionTimerMs(s, 16u);
    if (s->csbFmtownsUtilityAckVblanksRemaining != 5u ||
        s->csbFmtownsUtilityCsbDialogStage != 4) ++failures;
    (void)M11_GameView_TickSessionTimerMs(s, 67u);
    if (s->csbFmtownsUtilityAckVblanksRemaining != 1u ||
        s->csbFmtownsUtilityCsbDialogStage != 4) ++failures;
    s->pauseReasons = M11_GAME_PAUSE_REASON_FOCUS;
    (void)M11_GameView_TickSessionTimerMs(s, 1000u);
    if (s->csbFmtownsUtilityAckVblanksRemaining != 1u) ++failures;
    s->pauseReasons = 0;
    (void)M11_GameView_TickSessionTimerMs(s, 1u);
    if (s->csbFmtownsUtilityAckVblanksRemaining != 0u ||
        s->csbFmtownsUtilityCsbDialogStage != 5) ++failures;
    /* F2257 polls the CD device even while the entrance owns the screen.
     * Host elapsed time owns the track position, independently of idle ticks. */
    s->csbState.startup_entrance_active = 1;
    s->csbFmtownsCddaPlaying = 1;
    s->csbFmtownsCddaPaused = 0;
    s->csbFmtownsCddaSourceMsRemaining = 48000u;
    (void)M11_GameView_TickSessionTimerMs(s, 1000u);
    if (s->csbFmtownsCddaSourceMsRemaining != 47000u) ++failures;
    s->pauseReasons = M11_GAME_PAUSE_REASON_FOCUS;
    (void)M11_GameView_TickSessionTimerMs(s, 5000u);
    if (s->csbFmtownsCddaSourceMsRemaining != 47000u) ++failures;
    s->pauseReasons = 0;
    s->csbFmtownsCddaPaused = 1;
    (void)M11_GameView_TickSessionTimerMs(s, 5000u);
    if (s->csbFmtownsCddaSourceMsRemaining != 47000u) ++failures;
    s->csbFmtownsCddaPaused = 0;
    (void)M11_GameView_TickSessionTimerMs(s, 47001u);
    if (s->csbFmtownsCddaPlaying || s->csbFmtownsCddaSourceMsRemaining)
        ++failures;
    fprintf(stderr, "F31 entrance clock failures: %d\n", failures);
    free(p); free(s);
    return failures ? 1 : 0;
}
