#include <stdio.h>
#include <stdlib.h>
#include "m11_game_view.h"
#include "csb_v1_boot.h"

int main(void)
{
    M11_GameViewState *s = calloc(1, sizeof(*s));
    CSB_V1_BootProfile *p = calloc(1, sizeof(*p));
    int failures = 0;
    if (!s || !p) return 2;
    for (int v = 0; v < 2; ++v) {
        p->variant_id = v ? CSB_V1_VARIANT_ST21_EN : CSB_V1_VARIANT_ST20_EN;
        s->active = 1;
        s->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
        s->csbBootProfile = p;
        s->csbState.startup_entrance_active = 1;
        s->csbState.startup_entrance_opening_active = 1;
        s->csbState.startup_entrance_opening_step = 0;
        s->csbState.startup_entrance_opening_delay_ticks = 20;
        s->csbState.startup_entrance_dismissed = 0;
        for (int i = 1; i <= 20; ++i) {
            (void)M11_GameView_AdvanceIdleTick(s);
            if (s->csbState.startup_entrance_opening_step != (i == 20 ? 1 : 0)) ++failures;
        }
        for (int i = 2; i <= 31; ++i) {
            (void)M11_GameView_AdvanceIdleTick(s);
            if (!s->csbState.startup_entrance_opening_active ||
                s->csbState.startup_entrance_opening_step != i) ++failures;
        }
        (void)M11_GameView_AdvanceIdleTick(s);
        if (s->csbState.startup_entrance_opening_active ||
            s->csbState.startup_entrance_active ||
            !s->csbState.startup_entrance_dismissed) ++failures;
    }
    fprintf(stderr, "Atari entrance timing failures: %d\n", failures);
    free(p); free(s);
    return failures ? 1 : 0;
}
