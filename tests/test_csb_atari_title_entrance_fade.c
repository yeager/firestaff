#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "m11_game_view.h"
#include "csb_v1_boot.h"

/* TITLE.C F0437 in VBlanks: "Presents" (15) and the finished title (60) stay
 * only when the main loop asks for it, and a key or a click goes on at once. */
static int title_vblanks(M11_GameViewState *s, int hold, int input)
{
    static CSB_V1_StartupRuntimeAssetSession_PC34 session;
    int ticks = 0;
    session.valid = session.real_asset_matched = 1;
    session.csbStartupPackageIdentity = 1;
    s->csbStartupRuntimeAssetSession = &session;
    s->csbState.startup_title_active = 1;
    s->csbState.startup_title_frame = 0;
    s->csbAtariStTitleHoldEnabled = hold;
    s->csbAtariStTitleHoldVbl = 0;
    while (s->csbState.startup_title_frame < 68 && ticks < 1000) {
        const int frame = s->csbState.startup_title_frame;
        if (input == 1 && (frame == 15 || frame == 60))
            (void)M11_GameView_HandleInput(s, M12_MENU_INPUT_ACCEPT);
        if (input == 2 && (frame == 15 || frame == 60))
            (void)M11_GameView_HandlePointerButton(s, 10, 10, 2);
        (void)M11_GameView_AdvanceIdleTick(s);
        ++ticks;
    }
    s->csbStartupRuntimeAssetSession = NULL;
    return ticks;
}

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
        {
            const int plain = title_vblanks(s, 0, 0);
            const int held = title_vblanks(s, 1, 0);
            const int key = title_vblanks(s, 1, 1);
            const int click = title_vblanks(s, 1, 2);
            if (plain != 68 || held != 68 + 100 + 150 ||
                key != 68 || click != 68) {
                fprintf(stderr, "title VBlanks %d %d %d %d\n",
                        plain, held, key, click);
                ++failures;
            }
            s->csbState.startup_title_active = 1;
            s->csbState.startup_entrance_active = 0;
            s->csbAtariStTitleHoldEnabled = 0;
        }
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
