#include "m11_csb_amiga_credits_input.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(void)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    int failures = 0;
    M12_MenuInput input;
    if (!view || !profile) return 2;
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    view->csbState.startup_entrance_credits_active = 1;
    /* F0442 checks the keyboard buffer, including keys without a menu
     * binding. Fresh repeat events also enter through the early route. */
    const int editions[] = { CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_ST21_EN,
        CSB_V1_VARIANT_FMTOWNS_EN, CSB_V1_VARIANT_FMTOWNS_JA };
    for (size_t edition = 0; edition < sizeof(editions) / sizeof(editions[0]); ++edition) {
        profile->variant_id = editions[edition];
        for (int repeat = 0; repeat < 2; ++repeat) {
            input = M12_MENU_INPUT_NONE;
            if (!m11_csb_startup_credits_keydown(view, repeat, &input) ||
                input != M12_MENU_INPUT_ACCEPT) ++failures;
        }
        view->csbState.startup_entrance_credits_active = 0;
        if (m11_csb_startup_credits_keydown(view, 0, &input)) ++failures;
        view->csbState.startup_entrance_credits_active = 1;
    }
    /* COMMAND.C G2195 binds only main Return to C200. Suppress Space
     * and keypad Enter before host input translation. F0442 credits
     * still accept either fresh key. */
    const int amiga[] = { CSB_V1_VARIANT_AMIGA31_EN, CSB_V1_VARIANT_AMIGA31_MULTI,
        CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_AMIGA35_MULTI };
    view->csbState.startup_entrance_active = 1;
    for (size_t edition = 0; edition < sizeof(amiga) / sizeof(amiga[0]); ++edition) {
        profile->variant_id = amiga[edition];
        view->csbState.startup_entrance_credits_active = 0;
        if (m11_csb_amiga_entrance_ignored_keydown(view, 0, 0, 0) ||
            !m11_csb_amiga_entrance_ignored_keydown(view, 1, 0, 0))
            ++failures;
        if (!m11_csb_amiga_entrance_ignored_keydown(view, 0, 1, 0) ||
            !m11_csb_amiga_entrance_ignored_keydown(view, 0, 0, 1))
            ++failures;
        view->csbState.startup_entrance_credits_active = 1;
        view->csbState.startup_entrance_credits_remaining_ticks = 1800;
        view->csbEntranceCreditsFadePhase = M11_CSB_ST_FADE_NONE;
        if (!m11_csb_amiga_credits_initial_mouse_held(view, DM1_V1_MOUSE_MASK_LEFT_PC34) ||
            !m11_csb_amiga_credits_initial_mouse_held(view, DM1_V1_MOUSE_MASK_RIGHT_PC34) ||
            m11_csb_amiga_credits_initial_mouse_held(view, 0)) ++failures;
        view->csbState.startup_entrance_credits_remaining_ticks = 1799;
        if (m11_csb_amiga_credits_initial_mouse_held(view, DM1_V1_MOUSE_MASK_LEFT_PC34)) ++failures;
        if (m11_csb_amiga_entrance_ignored_keydown(view, 0, 1, 0) ||
            m11_csb_amiga_entrance_ignored_keydown(view, 0, 0, 1) ||
            !m11_csb_amiga_entrance_ignored_keydown(view, 1, 1, 0) ||
            !m11_csb_amiga_entrance_ignored_keydown(view, 1, 0, 1)) ++failures;
    }
    profile->variant_id = CSB_V1_VARIANT_ST20_EN;
    if (m11_csb_amiga_entrance_ignored_keydown(view, 1, 1, 1)) ++failures;
    profile->variant_id = CSB_V1_VARIANT_AMIGA31_EN;
    view->csbState.startup_entrance_active = 0;
    if (m11_csb_amiga_entrance_ignored_keydown(view, 1, 1, 1)) ++failures;
    printf("CSB credits keyboard failures %d\n", failures);
    free(profile); free(view);
    return failures != 0;
}
