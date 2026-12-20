#include "m11_game_view.h"
#include "csb_v1_boot.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    static const unsigned char done[] = {'D','O',0,0,0,0};
    static const struct {
        CSB_V1_VariantId variant;
        M11_GameInputResult expected;
    } cases[] = {
        {CSB_V1_VARIANT_AMIGA31_EN, M11_GAME_INPUT_REDRAW},
        {CSB_V1_VARIANT_AMIGA31_MULTI, M11_GAME_INPUT_RESTART_GAME},
        {CSB_V1_VARIANT_AMIGA35_EN, M11_GAME_INPUT_RESTART_GAME},
        {CSB_V1_VARIANT_AMIGA35_MULTI, M11_GAME_INPUT_RESTART_GAME}
    };
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    size_t i;
    if (!view || !profile) return 1;
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        M11_GameInputResult result;
        memset(view, 0, sizeof(*view));
        profile->variant_id = cases[i].variant;
        view->active = 1;
        view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
        view->csbBootProfile = profile;
        view->gameWon = 1;
        /* Before activation and during playback the ENDA source owns
         * a 50 Hz PAL clock independently of the gameplay speed. */
        if (M11_GameView_IdleTickIntervalMs(view, 100) != 20u ||
            M11_GameView_IdleTickIntervalMs(view, 200) != 20u)
            return 1;
        view->csbAmigaEndaActive = 1;
        if (M11_GameView_IdleTickIntervalMs(view, 100) != 20u)
            return 1;
        if (!csb_v1_amiga_enda_runtime_init(&view->csbAmigaEndaRuntime,
                                             done, sizeof(done))) return 1;
        result = M11_GameView_AdvanceIdleTick(view);
        if (M11_GameView_IdleTickIntervalMs(view, 100) == 20u)
            return 1;
        if (result != cases[i].expected || !view->csbAmigaEndaFinished) {
            fprintf(stderr, "CSB variant %d: unexpected result %d\n",
                    (int)cases[i].variant, (int)result);
            return 1;
        }
        if (cases[i].variant == CSB_V1_VARIANT_AMIGA31_EN &&
            M11_GameView_AdvanceIdleTick(view) != M11_GAME_INPUT_IGNORED)
            return 1;
    }
    /* At the TITL -> APPB boundary, a missing APPB must stop the
     * session instead of retrying authentication every idle tick. */
    memset(view, 0, sizeof(*view));
    profile->variant_id = CSB_V1_VARIANT_AMIGA31_MULTI;
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    view->csbState.startup_title_active = 1;
    view->csbAmigaTitlVbl = 606u;
    if (M11_GameView_AdvanceIdleTick(view) != M11_GAME_INPUT_RETURN_TO_MENU) {
        fputs("CSB Amiga missing APPB did not stop the title chain\n", stderr);
        return 1;
    }
    free(profile);
    free(view);
    puts("ok: CSB Amiga ENDA returns to APPB except A31E");
    return 0;
}
