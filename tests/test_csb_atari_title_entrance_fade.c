#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "m11_game_view.h"
#include "csb_v1_boot.h"

int main(void)
{
    M11_GameViewState *s = calloc(1, sizeof(*s));
    CSB_V1_BootProfile *p = calloc(1, sizeof(*p));
    CSB_V1_DungeonData *dungeon = calloc(1, sizeof(*dungeon));
    int failures = 0;
    if (!s || !p || !dungeon) return 2;
    for (int edition = 0; edition < 2; ++edition) {
        memset(s, 0, sizeof(*s));
        p->variant_id = edition ? CSB_V1_VARIANT_ST21_EN : CSB_V1_VARIANT_ST20_EN;
        p->runtime.dungeon_handle = dungeon;
        s->active = 1;
        s->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
        s->csbBootProfile = p;
        s->csbStartupExpectedPackageIdentity = 1;
        s->csbState.startup_title_active = 1;
        s->csbAtariStAnimationVbl = 1;
        s->csbAtariStAnimationEndVbl = 1;
        (void)M11_GameView_AdvanceIdleTick(s); /* F0439 enters */
        if (!s->csbState.startup_title_active ||
            s->csbState.startup_entrance_active) {
            ++failures;
            continue;
        }
        for (int i = 0; i < 7; ++i) (void)M11_GameView_AdvanceIdleTick(s);
        if (!s->csbState.startup_title_active ||
            s->csbState.startup_entrance_active) ++failures;
        (void)M11_GameView_AdvanceIdleTick(s);
        if (s->csbState.startup_title_active ||
            !s->csbState.startup_entrance_active) ++failures;
        (void)M11_GameView_HandlePointerButton(s, 250, 50, 2);
        if (s->csbState.startup_entrance_opening_active) ++failures;
        for (int i = 0; i < 8; ++i) (void)M11_GameView_AdvanceIdleTick(s);
        (void)M11_GameView_HandlePointerButton(s, 250, 50, 2);
        if (!s->csbState.startup_entrance_opening_active) ++failures;
    }
    fprintf(stderr, "Atari title entrance fade failures %d\n", failures);
    free(dungeon); free(p); free(s);
    return failures != 0;
}
