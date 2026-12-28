/* DOSBox-X reference capture procedure and limits are documented in
 * docs/parity/DM1_PC34_DOSBOX_HALL.md. The initial position is controlled.
 * Native turns are checked against the captured views. */
#include "asset_status_m12.h"
#include "dm1_v1_viewport_3d_pc34_compat.h"
#include "m11_game_view.h"
#include "render_sdl_m11.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static M11_GameViewState view;

static int check_pose(int direction, const char *expected)
{
    static uint8_t indexed[320 * 200], rgba[320 * 200 * 4], rgb[320 * 200 * 3];
    uint8_t palette[256][3];
    char actual[33] = {0};

    if (view.world.party.mapX != 1 || view.world.party.mapY != 3 ||
        view.world.party.direction != direction) {
        fprintf(stderr, "Unexpected PC34 Hall pose for direction %d\n", direction);
        return 0;
    }
    M11_GameView_Draw(&view, indexed, 320, 200);
    if (!dm1_viewport_3d_build_pc34_indexed_palette_for_map(
            M11_GameView_GetDungeonPaletteIndex(&view), &view.world.dungeon->maps[0], palette) ||
        M11_Render_SetIndexedPaletteRgb6(palette) != M11_RENDER_OK ||
        !M11_Render_ExpandIndexedRGBA(indexed, 320, 200, rgba, 320 * 4)) {
        fprintf(stderr, "PC34 palette expansion failed at (1,3,%d)\n", direction);
        return 0;
    }
    /* The captures contain full-screen RGB, including the HUD. */
    for (size_t i = 0; i < sizeof(indexed); ++i)
        memcpy(rgb + 3 * i, rgba + 4 * i, 3);
    if (!m12_bytes_md5_hex(rgb, sizeof(rgb), actual) || strcmp(actual, expected)) {
        fprintf(stderr, "PC34 (1,3,%d) RGB MD5 %s, expected DOSBox-X %s\n",
                direction, actual, expected);
        return 0;
    }
    printf("PC34 map 0 (1,3,%d) matches DOSBox-X RGB MD5 %s\n", direction, actual);
    return 1;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    if (!archive || !*archive) return 77;
    FILE *file = fopen(archive, "rb");
    if (!file) {
        if (errno == ENOENT) return 77;
        perror("PC34 archive");
        return 1;
    }
    fclose(file);

    int ok = 0;
    M11_GameView_Init(&view);
    if (!M11_GameView_StartDm1(&view, archive) || view.world.party.mapIndex != 0 ||
        M11_Render_Init(640, 400, M11_SCALE_2X) != M11_RENDER_OK) {
        fprintf(stderr, "PC34 Hall initialization failed\n");
    } else {
        view.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
        view.world.party.mapX = 1;
        view.world.party.mapY = 3;
        view.world.party.direction = 2;
        ok = check_pose(2, "809e98741a7182297ae7607427dea461");
        ok &= M11_GameView_HandleInput(&view, M12_MENU_INPUT_TURN_RIGHT) != M11_GAME_INPUT_IGNORED;
        ok &= check_pose(3, "d3b06e660cc11a829bf8d3819f303f66");
        ok &= M11_GameView_HandleInput(&view, M12_MENU_INPUT_TURN_RIGHT) != M11_GAME_INPUT_IGNORED;
        ok &= check_pose(0, "60d5cdafe8ecd270b535c4adbdb5724f");
        ok &= M11_GameView_HandleInput(&view, M12_MENU_INPUT_TURN_LEFT) != M11_GAME_INPUT_IGNORED;
        ok &= check_pose(3, "d3b06e660cc11a829bf8d3819f303f66");
        ok &= M11_GameView_HandleInput(&view, M12_MENU_INPUT_TURN_LEFT) != M11_GAME_INPUT_IGNORED;
        ok &= check_pose(2, "809e98741a7182297ae7607427dea461");
        M11_Render_Shutdown();
    }
    M11_GameView_Shutdown(&view);
    return ok ? 0 : 1;
}
