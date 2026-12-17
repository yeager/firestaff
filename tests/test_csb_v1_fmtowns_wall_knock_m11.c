#include "m11_game_view.h"
#include "csb_v1_boot.h"
#include "csb_v1_dungeon_loader_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int read_left(void *user, struct M11_Dm1CurrentMouseState *out)
{
    (void)user;
    out->buttons = 2;
    return 1;
}

int main(void)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    CSB_V1_DungeonData dungeon = {0};
    unsigned char raw[9] = {0x20,0x20,0x20,0x20,0xc1,0x20,0x20,0x20,0x20};
    unsigned char layout[32] = {
        0x0d,0xfc,1,0, 0xe8,2,0xea,2,
        9,0,4,0,80,0,56,0,
        2,0,0xe8,2,111,0,14,0,
        1,0,0xe8,2,112,0,14,0
    };
    int ok;
    if (!view || !profile) return 2;
    M11_GameView_Init(view);
    csb_v1_runtime_init(&profile->runtime, NULL);
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 3;
    dungeon.level_heights[0] = 3;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    profile->variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    profile->fmtowns_layout696_bytes = layout;
    profile->fmtowns_layout696_size = sizeof(layout);
    profile->runtime.variant_id = profile->variant_id;
    profile->runtime.dungeon_handle = &dungeon;
    profile->runtime.current_level = 0;
    profile->runtime.party_x = 1;
    profile->runtime.party_y = 2;
    profile->runtime.party_dir = 0;
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    strcpy(view->sourceId, "csb");
    view->csbBootProfile = profile;
    view->dm1CurrentMouse.readCurrent = read_left;
    (void)M11_GameView_HandlePointerButton(view, 112, 47, 2);
    ok = view->dm1PressingClosedWall && view->dm1IgnoreMouseMovements &&
         view->dm1SourcePointerHidden;
    if (!ok) fprintf(stderr, "F31 public pointer did not press the imaginary wall\n");
    /* The test owns these borrowed pointers. */
    view->csbBootProfile = NULL;
    free(profile);
    free(view);
    return ok ? 0 : 1;
}
