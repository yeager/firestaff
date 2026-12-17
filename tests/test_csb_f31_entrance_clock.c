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
    for (int language = 0; language < 2; ++language) {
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
        s->csbFmtownsFrameTimerARemaining = 0;
        if (M11_GameView_IdleTickIntervalMs(s, 100) != 16u) ++failures;
        int final_frame_seen = 0;
        for (unsigned int host = 1; host <= 118; ++host) {
            unsigned int source = host * 16000u / 16632u;
            int expected = source < 20u ? 0 : 1 + (int)((source - 20u) / 3u);
            (void)M11_GameView_AdvanceIdleTick(s);
            if (final_frame_seen) {
                if (s->csbState.startup_entrance_opening_active ||
                    s->csbState.startup_entrance_active) ++failures;
                break;
            }
            if (!s->csbState.startup_entrance_opening_active ||
                s->csbState.startup_entrance_opening_step != expected) ++failures;
            if (expected == 31) final_frame_seen = 1;
        }
        if (!final_frame_seen) ++failures;
    }
    fprintf(stderr, "F31 entrance clock failures: %d\n", failures);
    free(p); free(s);
    return failures ? 1 : 0;
}
