#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "m11_game_view.h"
#include "csb_v1_boot.h"

int main(void)
{
    M11_GameViewState *s = calloc(1, sizeof(*s));
    CSB_V1_BootProfile *p = calloc(1, sizeof(*p));
    int failures = 0;
    if (!s || !p) return 2;
    for (int edition = 0; edition < 2; ++edition) {
        memset(s, 0, sizeof(*s));
        p->variant_id = edition ? CSB_V1_VARIANT_ST21_EN : CSB_V1_VARIANT_ST20_EN;
        s->active = 1;
        s->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
        s->csbBootProfile = p;
        s->csbStartupExpectedPackageIdentity = 1;
        s->csbState.startup_entrance_active = 1;
        M12_MenuInput keys[] = { M12_MENU_INPUT_ACCEPT, M12_MENU_INPUT_ACTION };
        for (int i = 0; i < 2; ++i) {
            (void)M11_GameView_HandleInput(s, keys[i]);
            if (s->csbState.startup_entrance_opening_active) ++failures;
            s->csbState.startup_entrance_opening_active = 0;
        }
        (void)M11_GameView_HandlePointerButton(s, 244, 45, DM1_V1_MOUSE_MASK_LEFT_PC34);
        if (!s->csbState.startup_entrance_opening_active) ++failures;
        s->csbState.startup_entrance_opening_active = 0;
        s->csbState.startup_entrance_credits_active = 1;
        (void)M11_GameView_HandleInput(s, M12_MENU_INPUT_ACCEPT);
        for (int tick = 0; tick < 16; ++tick) (void)M11_GameView_AdvanceIdleTick(s);
        if (s->csbState.startup_entrance_credits_active ||
            s->csbState.startup_entrance_opening_active) ++failures;
    }
    fprintf(stderr, "Atari entrance keyboard failures %d\n", failures);
    M11_Audio_Shutdown(&s->audioState);
    free(p); free(s);
    return failures != 0;
}
