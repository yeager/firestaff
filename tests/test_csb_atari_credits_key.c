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
    for (int edition = 0; edition < 2; ++edition) {
        profile->variant_id = edition ? CSB_V1_VARIANT_ST21_EN : CSB_V1_VARIANT_ST20_EN;
        for (int repeat = 0; repeat < 2; ++repeat) {
            input = M12_MENU_INPUT_NONE;
            if (!m11_csb_startup_credits_keydown(view, repeat, &input) ||
                input != M12_MENU_INPUT_ACCEPT) ++failures;
        }
        view->csbState.startup_entrance_credits_active = 0;
        if (m11_csb_startup_credits_keydown(view, 0, &input)) ++failures;
        view->csbState.startup_entrance_credits_active = 1;
    }
    printf("Atari credits keyboard failures %d\n", failures);
    free(profile); free(view);
    return failures != 0;
}
