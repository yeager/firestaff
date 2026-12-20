#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "m11_game_view.h"
#include "csb_v1_boot.h"
#include "../src/engine/m11_csb_atari_st_fade.h"
#include "../src/engine/m11_csb_amiga_credits_input.h"

int main(void)
{
    M11_GameViewState *s = calloc(1, sizeof(*s));
    CSB_V1_BootProfile *p = calloc(1, sizeof(*p));
    unsigned char *image = malloc(320u * 200u), *frame = malloc(320u * 200u);
    int failures = 0;
    if (!s || !p || !image || !frame) return 2;
    for (int i = 0; i < 320 * 200; ++i) image[i] = (unsigned char)(i % 16);
    for (unsigned step = 0; step <= 8; ++step) {
        uint16_t in = (uint16_t)(((step < 7 ? step : 7) << 8) |
            ((step < 3 ? step : 3) << 4) | (step < 5 ? step : 5));
        uint16_t out = (uint16_t)(((step < 7 ? 7 - step : 0) << 8) |
            ((step < 3 ? 3 - step : 0) << 4) | (step < 5 ? 5 - step : 0));
        if (m11_csb_atari_st_fade_rgb3(0x735, M11_CSB_ST_FADE_IN, step) != in ||
            m11_csb_atari_st_fade_rgb3(0x735, M11_CSB_ST_FADE_OUT, step) != out ||
            m11_csb_atari_st_fade_rgb3(0x735, M11_CSB_ST_FADE_NONE, step) != 0x735)
            ++failures;
    }
    for (int edition = 0; edition < 2; ++edition) {
        memset(s, 0, sizeof(*s));
        p->variant_id = edition ? CSB_V1_VARIANT_ST21_EN : CSB_V1_VARIANT_ST20_EN;
        p->graphics_verified = 1;
        strcpy(p->graphics_path, "synthetic");
        s->active = 1;
        s->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
        s->csbBootProfile = p;
        s->csbStartupExpectedPackageIdentity = 1;
        s->csbState.startup_entrance_active = 1;
        if (!M11_AssetLoader_InitDecodedOnly(&s->assetLoader, "synthetic") ||
            !M11_AssetLoader_InstallDecodedPixels(&s->assetLoader, 5, image, 320, 200))
            return 3;
        (void)M11_GameView_HandlePointerButton(s, 247, 187, 2);
        if (s->csbState.startup_entrance_credits_active) ++failures;
        (void)M11_GameView_HandlePointerButton(s, 248, 187, 2);
        if (s->csbState.startup_entrance_credits_active) ++failures;
        (void)M11_GameView_HandlePointerButton(s, 250, 50, 2);
        if (s->csbState.startup_entrance_opening_active) ++failures;
        for (int i = 0; i < 8; ++i) (void)M11_GameView_AdvanceIdleTick(s);
        if (!s->csbState.startup_entrance_credits_active ||
            s->csbState.startup_entrance_credits_remaining_ticks != 1800) ++failures;
        memset(frame, 0xff, 320u * 200u);
        M11_GameView_Draw(s, frame, 320, 200);
        if (memcmp(frame, image, 320u * 200u)) ++failures;
        for (int i = 0; i < 8; ++i) (void)M11_GameView_AdvanceIdleTick(s);
        if (s->csbState.startup_entrance_credits_remaining_ticks != 1800) ++failures;
        /* A click released before the first VBlank cannot dismiss credits. */
        (void)M11_GameView_HandlePointerButton(s, 0, 0, 1);
        if (s->csbEntranceCreditsFadePhase != M11_CSB_ST_FADE_NONE) ++failures;
        (void)M11_GameView_AdvanceIdleTick(s);
        if (m11_csb_atari_st_credits_sample_mouse(s, 0) != M11_GAME_INPUT_IGNORED ||
            s->csbEntranceCreditsFadePhase != M11_CSB_ST_FADE_NONE) ++failures;
        /* A button held through the first VBlank is sampled by the host. */
        if (m11_csb_atari_st_credits_sample_mouse(s, 1) != M11_GAME_INPUT_REDRAW)
            ++failures;
        for (int i = 0; i < 16; ++i) (void)M11_GameView_AdvanceIdleTick(s);
        if (s->csbState.startup_entrance_credits_active) ++failures;
        (void)M11_GameView_HandlePointerButton(s, 293, 199, 2);
        for (int i = 0; i < 17; ++i) (void)M11_GameView_AdvanceIdleTick(s);
        (void)M11_GameView_HandleInput(s, M12_MENU_INPUT_ACCEPT);
        for (int i = 0; i < 16; ++i) (void)M11_GameView_AdvanceIdleTick(s);
        if (s->csbState.startup_entrance_credits_active ||
            s->csbState.startup_entrance_opening_active) ++failures;
        (void)M11_GameView_HandlePointerButton(s, 250, 190, 2);
        for (int i = 0; i < 16; ++i) (void)M11_GameView_AdvanceIdleTick(s);
        for (int i = 0; i < 1800; ++i) (void)M11_GameView_AdvanceIdleTick(s);
        if (!s->csbState.startup_entrance_credits_active ||
            s->csbState.startup_entrance_credits_remaining_ticks != 0) ++failures;
        for (int i = 0; i < 16; ++i) (void)M11_GameView_AdvanceIdleTick(s);
        if (s->csbState.startup_entrance_credits_active ||
            !s->csbState.startup_entrance_active) ++failures;
        /* F0442 does not drain the Atari keyboard buffer while the
         * entrance fades out or credits fade in. A key in either interval
         * dismisses credits only after the fade completes. */
        for (int key_phase = 0; key_phase < 2; ++key_phase) {
            M12_MenuInput input = M12_MENU_INPUT_NONE;
            (void)M11_GameView_HandlePointerButton(s, 250, 190, 2);
            if (key_phase == 1) {
                for (int i = 0; i < 8; ++i)
                    (void)M11_GameView_AdvanceIdleTick(s);
            }
            if (!m11_csb_startup_credits_keydown(s, 0, &input) ||
                input != M12_MENU_INPUT_ACCEPT) ++failures;
            (void)M11_GameView_HandleInput(s, input);
            for (int i = 0; i < (key_phase ? 8 : 16); ++i)
                (void)M11_GameView_AdvanceIdleTick(s);
            if (!s->csbState.startup_entrance_credits_active ||
                s->csbEntranceCreditsFadePhase != M11_CSB_ST_FADE_NONE ||
                s->csbState.startup_entrance_credits_remaining_ticks != 1800 ||
                !s->csbAtariStCreditsKeyPending)
                ++failures;
            (void)M11_GameView_AdvanceIdleTick(s);
            if (s->csbEntranceCreditsFadePhase != M11_CSB_ST_FADE_OUT ||
                s->csbAtariStCreditsKeyPending)
                ++failures;
            for (int i = 0; i < 16; ++i)
                (void)M11_GameView_AdvanceIdleTick(s);
            if (s->csbState.startup_entrance_credits_active ||
                s->csbState.startup_entrance_credits_remaining_ticks != 0)
                ++failures;
        }
        /* G0588 is a level, not a new mouse-down event. A held press
         * survives F0436, while a press released during the fade does not. */
        for (int held = 0; held < 2; ++held) {
            (void)M11_GameView_HandlePointerButton(s, 250, 190, 2);
            if (m11_csb_atari_st_credits_sample_mouse(s, 2) !=
                M11_GAME_INPUT_IGNORED) ++failures;
            for (int i = 0; i < 16; ++i)
                (void)M11_GameView_AdvanceIdleTick(s);
            if (!m11_csb_atari_st_credits_waiting_for_mouse(s)) ++failures;
            (void)M11_GameView_AdvanceIdleTick(s);
            if (held) {
                if (m11_csb_atari_st_credits_sample_mouse(s, 2) !=
                    M11_GAME_INPUT_REDRAW ||
                    s->csbEntranceCreditsFadePhase != M11_CSB_ST_FADE_OUT)
                    ++failures;
            } else {
                if (m11_csb_atari_st_credits_sample_mouse(s, 0) !=
                    M11_GAME_INPUT_IGNORED ||
                    s->csbEntranceCreditsFadePhase != M11_CSB_ST_FADE_NONE)
                    ++failures;
                (void)M11_GameView_HandlePointerButton(s, 0, 0, 1);
            }
            for (int i = 0; i < 16; ++i)
                (void)M11_GameView_AdvanceIdleTick(s);
            if (s->csbState.startup_entrance_credits_active) ++failures;
        }
        /* F0442:1066-1072 waits for a VBlank before checking the
         * keyboard buffer, even after the palette has reached full color. */
        (void)M11_GameView_HandlePointerButton(s, 250, 190, 2);
        for (int i = 0; i < 16; ++i) (void)M11_GameView_AdvanceIdleTick(s);
        if (!s->csbState.startup_entrance_credits_active ||
            s->csbState.startup_entrance_credits_remaining_ticks != 1800 ||
            s->csbEntranceCreditsFadePhase != M11_CSB_ST_FADE_NONE) ++failures;
        (void)M11_GameView_HandleInput(s, M12_MENU_INPUT_NONE);
        if (s->csbAtariStCreditsKeyPending) ++failures;
        (void)M11_GameView_HandleInput(s, M12_MENU_INPUT_ACCEPT);
        if (!s->csbAtariStCreditsKeyPending ||
            s->csbEntranceCreditsFadePhase != M11_CSB_ST_FADE_NONE) ++failures;
        (void)M11_GameView_AdvanceIdleTick(s);
        if (s->csbAtariStCreditsKeyPending ||
            s->csbEntranceCreditsFadePhase != M11_CSB_ST_FADE_OUT) ++failures;
        for (int i = 0; i < 16; ++i) (void)M11_GameView_AdvanceIdleTick(s);
        if (s->csbState.startup_entrance_credits_active) ++failures;
        M11_AssetLoader_Shutdown(&s->assetLoader);
    }
    fprintf(stderr, "Atari credits fade failures %d\n", failures);
    free(frame); free(image); free(p); free(s);
    return failures != 0;
}
