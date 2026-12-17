#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "m11_game_view.h"
#include "csb_v1_boot.h"

int main(void)
{
    M11_GameViewState *s = calloc(1, sizeof(*s));
    CSB_V1_BootProfile *p = calloc(1, sizeof(*p));
    unsigned char *image = malloc(320u * 200u), *frame = malloc(320u * 200u);
    int failures = 0;
    if (!s || !p || !image || !frame) return 2;
    for (int i = 0; i < 320 * 200; ++i) image[i] = (unsigned char)(i % 16);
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
        if (!s->csbState.startup_entrance_credits_active ||
            s->csbState.startup_entrance_credits_remaining_ticks != 1800) ++failures;
        memset(frame, 0xff, 320u * 200u);
        M11_GameView_Draw(s, frame, 320, 200);
        if (memcmp(frame, image, 320u * 200u)) ++failures;
        (void)M11_GameView_HandlePointerButton(s, 0, 0, 1);
        if (s->csbState.startup_entrance_credits_active ||
            s->csbState.startup_entrance_opening_active) ++failures;
        (void)M11_GameView_HandlePointerButton(s, 293, 199, 2);
        if (!s->csbState.startup_entrance_credits_active) ++failures;
        (void)M11_GameView_HandleInput(s, M12_MENU_INPUT_ACCEPT);
        if (s->csbState.startup_entrance_credits_active ||
            s->csbState.startup_entrance_opening_active) ++failures;
        (void)M11_GameView_HandlePointerButton(s, 250, 190, 2);
        for (int i = 0; i < 1799; ++i) (void)M11_GameView_AdvanceIdleTick(s);
        if (!s->csbState.startup_entrance_credits_active) ++failures;
        (void)M11_GameView_AdvanceIdleTick(s);
        if (s->csbState.startup_entrance_credits_active ||
            !s->csbState.startup_entrance_active) ++failures;
        M11_AssetLoader_Shutdown(&s->assetLoader);
    }
    fprintf(stderr, "Atari credits failures %d\n", failures);
    free(frame); free(image); free(p); free(s);
    return failures != 0;
}
