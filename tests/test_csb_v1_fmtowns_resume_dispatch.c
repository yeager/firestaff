#include "m11_game_view.h"
#include "csb_v1_boot.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    int ok = 0;
    if (!view || !profile) goto done;
    profile->variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    view->csbState.startup_entrance_active = 1;
    view->csbFmtownsResumeDialogActive = 1;
    /* Missing save: retry retains the modal; right clicks and outside
       clicks cannot dismiss it. The source Cancel restores Entrance. */
    #if defined(_WIN32)
    if (_putenv_s("FIRESTAFF_QUICKSAVE_PATH",
                  "firestaff-nonexistent-resume-test-dir/CSBGAME.DAT")) goto done;
#else
    if (setenv("FIRESTAFF_QUICKSAVE_PATH",
               "firestaff-nonexistent-resume-test-dir/CSBGAME.DAT", 1)) goto done;
#endif
    if (M11_GameView_HandlePointerButton(view, 100, 105,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_IGNORED ||
        !view->csbFmtownsResumeDialogActive) goto done;
    if (M11_GameView_HandlePointerButton(view, 100, 143,
            DM1_V1_MOUSE_MASK_RIGHT_PC34) != M11_GAME_INPUT_IGNORED ||
        !view->csbFmtownsResumeDialogActive) goto done;
    if (M11_GameView_HandlePointerButton(view, 63, 143,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_IGNORED ||
        !view->csbFmtownsResumeDialogActive) goto done;
    if (M11_GameView_HandlePointerButton(view, 100, 143,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        view->csbFmtownsResumeDialogActive ||
        !view->csbState.startup_entrance_active) goto done;
    ok = 1;
done:
    free(profile);
    free(view);
    puts(ok ? "PASS" : "FAIL");
    return !ok;
}
