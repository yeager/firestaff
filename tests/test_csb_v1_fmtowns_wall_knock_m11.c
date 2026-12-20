#include "m11_game_view.h"
#include "csb_v1_boot.h"
#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "dm1_v1_mouse_routes_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(condition, message) do { \
    if (!(condition)) { fprintf(stderr, "FAIL: %s\n", message); ++failures; } \
} while (0)

/* Exercise F0377 through the public M11 pointer entry, using a minimal
 * native door and C696 layout. No original files are required. */
static void check_f31_button_page_ownership(int japanese)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    CSB_V1_DungeonData *dungeon = calloc(1, sizeof(*dungeon));
    unsigned char raw[160] = {0};
    unsigned char layout[16] = {
        0x0d, 0xfc, 1, 0, 0xa1, 7, 0xa1, 7,
        0, 0, 4, 0, 171, 0, 48, 0
    };
    CHECK(view && profile && dungeon, "allocate F31 button fixture");
    if (!view || !profile || !dungeon) goto done;
    csb_v1_runtime_init(&profile->runtime, NULL);
    profile->variant_id = japanese ? CSB_V1_VARIANT_FMTOWNS_JA : CSB_V1_VARIANT_FMTOWNS_EN;
    profile->runtime.variant_id = profile->variant_id;
    profile->fmtowns_layout696_bytes = layout;
    profile->fmtowns_layout696_size = sizeof(layout);
    profile->runtime.dungeon_handle = dungeon;
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 1;
    profile->runtime.party_state.LeaderHandThing = THING_NONE;
    profile->runtime.champion_count = 1;
    profile->runtime.leader_index = 0;
    profile->runtime.party_x = 0;
    profile->runtime.party_y = 1;
    profile->runtime.party_dir = 0;
    dungeon->level_count = 1;
    dungeon->level_widths[0] = 1;
    dungeon->level_heights[0] = 2;
    dungeon->level_offsets[0] = 80;
    dungeon->square_bytes = 1;
    dungeon->square_first_thing_base = 62;
    dungeon->square_first_thing_count = 1;
    dungeon->thing_data_bases[0] = 70;
    dungeon->thing_type_counts[0] = 1;
    dungeon->raw_data = raw;
    dungeon->raw_size = sizeof(raw);
    raw[80] = 0x98; /* front-facing door with a Thing list */
    raw[81] = 0x20; /* party corridor */
    raw[70] = raw[71] = 0xff; /* door next Thing */
    raw[72] = 0x40; /* DOOR.Button */
    csb_v1_dungeon_set_current(dungeon);
    csb_v1_dungeon_set_current_level(0);
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    strcpy(view->sourceId, "csb");
    view->world.party.championCount = 1;
    view->world.party.activeChampionIndex = -1;
    view->world.party.champions[0].present = 1;
    view->world.party.champions[0].hp.current = 100;
    view->championDeathHandledMask = 1;
    for (int stale = 0; stale < 4; ++stale) {
        view->csbAtariStSourceViewportValid = stale != 0;
        view->csbAtariStSourceViewportLevel = stale == 3;
        view->csbAtariStSourceViewportX = stale == 1;
        view->csbAtariStSourceViewportY = 1;
        view->csbAtariStSourceViewportDirection = stale == 2;
        CHECK(M11_GameView_HandlePointerButton(view, 171, (japanese ? 31 : 33) + 48,
                  DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW &&
                  profile->runtime.timeline_queue.eventCount == 0,
              "F31 stale or absent C05 cannot queue a door");
    }
    view->csbAtariStSourceViewportValid = 1;
    view->csbAtariStSourceViewportLevel = 0;
    view->csbAtariStSourceViewportX = 0;
    view->csbAtariStSourceViewportDirection = 0;
    CHECK(M11_GameView_HandlePointerButton(view, 171, (japanese ? 31 : 33) + 48,
              DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW &&
              profile->runtime.timeline_queue.eventCount == 1,
          "F31 current C05 queues the native door");
    dungeon->raw_data = NULL;
    csb_v1_dungeon_set_current(NULL);
    dungeon = NULL;
done:
    free(dungeon);
    free(profile);
    free(view);
}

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
    check_f31_button_page_ownership(0);
    check_f31_button_page_ownership(1);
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
    return ok && !failures ? 0 : 1;
}
