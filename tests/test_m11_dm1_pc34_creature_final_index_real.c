/* Original PC34 F0115 draw-list final-index comparison. The status is
 * diagnostic evidence, not proof that a matching pixel retains draw ownership. */
#include "m11_game_view.h"
#include "render_sdl_m11.h"
#include <stdio.h>
#include <stdlib.h>

static unsigned char frame[320u * 200u];
static unsigned char status[224u * 136u];

int main(void)
{
    const char* archive = getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    static M11_GameViewState state;
    unsigned int totals[4] = {0};
    if (!archive || !*archive) return 77;
    M11_GameView_Init(&state);
    if (!M11_GameView_StartDm1(&state, archive)) return 77;
    state.world.party.mapIndex = 1;
    state.world.party.mapX = 7;
    state.world.party.mapY = 5;
    state.world.party.direction = 1;
    state.world.newPartyMapIndex = 1;
    (void)M11_GameView_AdvanceIdleTick(&state);
    if (M11_Render_Init(640, 400, M11_SCALE_2X) != M11_RENDER_OK) return 1;
    state.world.party.mapX = 0;
    state.world.party.mapY = 19;
    state.world.party.direction = 1;
    M11_GameView_Draw(&state, frame, 320, 200);
    if (M11_GameView_GetDm1CreatureDrawOverflow() ||
        M11_GameView_GetDm1CreatureDrawCount() != 6u) { /* F0115 draws all four cells of D3L */
        fprintf(stderr, "creature draws: %u, overflow %d\n",
                (unsigned int)M11_GameView_GetDm1CreatureDrawCount(),
                M11_GameView_GetDm1CreatureDrawOverflow());
        return 2;
    }
    if (getenv("FIRESTAFF_TEST_DM1_CREATURE_FINAL_INDEX_DISABLED")) {
        unsigned int width = 0, height = 0;
        int captured = M11_GameView_CopyDm1CreatureDrawFinalIndexStatus(
            &state, 0, status, sizeof(status), &width, &height);
        M11_GameView_Shutdown(&state);
        M11_Render_Shutdown();
        return captured ? 8 : 0;
    }
    for (unsigned int draw = 0; draw < 6u; ++draw) {
        unsigned int width = 0, height = 0;
        if (!M11_GameView_CopyDm1CreatureDrawFinalIndexStatus(
                &state, draw, status, sizeof(status), &width, &height) ||
            !width || !height || width * height > sizeof(status)) return 3;
        for (unsigned int pixel = 0; pixel < width * height; ++pixel) {
            if (status[pixel] > 3u) return 4;
            ++totals[status[pixel]];
        }
        if (M11_GameView_CopyDm1CreatureDrawFinalIndexStatus(
                &state, draw, status, width * height - 1u,
                &width, &height)) return 5;
    }
    if (totals[0] != 9990u || totals[1] != 3550u ||
        totals[2] != 0u || totals[3] != 988u) {
        fprintf(stderr, "creature final index: %u %u %u %u\n",
                totals[0], totals[1], totals[2], totals[3]);
        return 6;
    }
    state.world.party.mapX = 1;
    if (M11_GameView_CopyDm1CreatureDrawFinalIndexStatus(
            &state, 0, status, sizeof(status), &totals[0], &totals[1]))
        return 7;
    M11_GameView_Shutdown(&state);
    M11_Render_Shutdown();
    return 0;
}
