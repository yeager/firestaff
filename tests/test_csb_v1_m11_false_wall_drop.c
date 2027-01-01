/* CLIKVIEW.C F0377:452-465: in front of a wall, a held object can only be put
 * on the party's own square. F0172 makes a closed false wall a wall as well. */
#include "csb_v1_boot.h"
#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "dm1_v1_mouse_routes_pc34_compat.h"
#include "m11_game_view.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(condition, message) do { \
    if (!(condition)) { fprintf(stderr, "FAIL: %s\n", message); ++failures; } \
} while (0)

enum { HELD = 5 << 10, AHEAD = HELD | 1, UNDERFOOT = HELD | 2 };

/* Click the floor of the square ahead, or of the party's own square. Returns
 * 1 when the object left the hand. */
static int drop(unsigned char ahead, int y)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    CSB_V1_DungeonData *dungeon = calloc(1, sizeof(*dungeon));
    unsigned char raw[160] = {0};
    int dropped = -1;

    if (!view || !profile || !dungeon) { ++failures; goto done; }
    csb_v1_runtime_init(&profile->runtime, NULL);
    profile->variant_id = CSB_V1_VARIANT_ST21_EN;
    profile->runtime.variant_id = profile->variant_id;
    profile->runtime.dungeon_handle = dungeon;
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 1;
    profile->runtime.party_state.Champions[0].CurrentHealth = 100;
    profile->runtime.party_state.LeaderHandThing = HELD;
    profile->runtime.champion_count = 1;
    profile->runtime.leader_index = 0;
    profile->runtime.current_level = 0;
    profile->runtime.party_dir = 0;
    profile->runtime.party_x = 0;
    profile->runtime.party_y = 1;
    dungeon->level_count = 1;
    dungeon->level_widths[0] = 1;
    dungeon->level_heights[0] = 2;
    dungeon->level_offsets[0] = 80;
    dungeon->square_bytes = 1;
    dungeon->square_first_thing_base = 62;
    dungeon->square_first_thing_count = 2;
    dungeon->thing_data_bases[5] = 20;
    dungeon->thing_type_counts[5] = 3;
    dungeon->raw_data = raw;
    dungeon->raw_size = sizeof(raw);
    raw[80] = ahead;
    raw[81] = 0x30;
    raw[62] = AHEAD & 255; raw[63] = AHEAD >> 8;
    raw[64] = UNDERFOOT & 255; raw[65] = UNDERFOOT >> 8;
    for (int i = 0; i < 3; ++i) { raw[20 + 4 * i] = 0xfe; raw[21 + 4 * i] = 0xff; }
    csb_v1_dungeon_set_current(dungeon);
    csb_v1_dungeon_set_current_level(0);
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    strcpy(view->sourceId, "csb");
    view->leaderHandObjectPresent = 1;
    view->leaderHandThing = HELD;
    view->world.party.championCount = 1;
    view->world.party.champions[0].present = 1;
    view->world.party.champions[0].hp.current = 100;
    (void)M11_GameView_HandlePointerButton(view, 70, y,
                                           DM1_V1_MOUSE_MASK_LEFT_PC34);
    dropped = profile->runtime.party_state.LeaderHandThing == THING_NONE;
    dungeon->raw_data = NULL;
    csb_v1_dungeon_set_current(NULL); /* Frees the dungeon. */
    dungeon = NULL;
done:
    free(dungeon);
    free(profile);
    free(view);
    return dropped;
}

int main(void)
{
    enum { FAR_PILE = 130, NEAR_PILE = 160 };
    CHECK(drop(0x30, FAR_PILE) == 1, "a thing can be put on the open square ahead");
    CHECK(drop(0xd4, FAR_PILE) == 1, "a thing can be put in an open false wall");
    CHECK(drop(0xd0, FAR_PILE) == 0, "nothing can be put inside a closed false wall");
    CHECK(drop(0xd0, NEAR_PILE) == 1, "a thing can be put down before a false wall");
    CHECK(drop(0x10, FAR_PILE) == 0, "nothing can be put inside a wall");
    puts(failures ? "FAIL" : "PASS");
    return failures != 0;
}
