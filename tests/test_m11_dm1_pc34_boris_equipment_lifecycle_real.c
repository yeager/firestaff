/* Authentic Boris equipment with controlled approach/death probes.
 * No items or statistic bonuses are fabricated. Death sets only HP=0 and
 * invokes the production F0319 observer; it is not a natural combat proof.
 * CHAMPION.C F0299:343-347/476-486, F0300:524, F0302:704-709,
 * F0318:1544-1547 require balanced modifiers for inventory and death. */
#include "m11_game_view.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
static unsigned char frame[320 * 200];
static int click(M11_GameViewState *s, int x, int y)
{
    M11_GameView_Draw(s, frame, 320, 200);
    return M11_GameView_HandlePointerButton(s, x, y, M11_DM1_MOUSE_MASK_LEFT) !=
           M11_GAME_INPUT_IGNORED;
}
static int luck(const M11_GameViewState *s, int wanted)
{
    for (int i = 0; i < 3; ++i)
        if (s->world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][i] != wanted)
            return 0;
    return 1;
}
static int owners(const M11_GameViewState *state, unsigned short key)
{
    const unsigned short identity = key & 0x3fffu;
    int owners = 0;
    unsigned short hand = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state);
    if (hand != THING_NONE && hand != THING_ENDOFLIST && (hand & 0x3fffu) == identity)
        ++owners;
    for (int c = 0; c < CHAMPION_MAX_PARTY; ++c)
        for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot) {
            unsigned short thing = state->world.party.champions[c].inventory[slot];
            if (thing != THING_NONE && thing != THING_ENDOFLIST && (thing & 0x3fffu) == identity)
                ++owners;
        }
    for (int m = 0; m < state->world.dungeon->header.mapCount; ++m)
        for (int x = 0; x < state->world.dungeon->maps[m].width; ++x)
            for (int y = 0; y < state->world.dungeon->maps[m].height; ++y) {
                unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
                    state->world.dungeon, state->world.things, m, x, y);
                int guard = 0;
                while (thing != THING_NONE && thing != THING_ENDOFLIST && guard++ < 4096) {
                    if ((thing & 0x3fffu) == identity)
                        ++owners;
                    thing = F0512_DUNGEON_GetThingNext_Compat(state->world.things, thing);
                }
                if (guard >= 4096)
                    return -1;
            }
    return owners;
}

static int locate_group(const M11_GameViewState *state, int wanted, int *outX, int *outY,
                        unsigned *outCells)
{
    for (int map = 0; map < state->world.dungeon->header.mapCount; ++map)
        for (int x = 0; x < state->world.dungeon->maps[map].width; ++x)
            for (int y = 0; y < state->world.dungeon->maps[map].height; ++y) {
                unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
                    state->world.dungeon, state->world.things, map, x, y);
                int guard = 0;
                while (thing != THING_NONE && thing != THING_ENDOFLIST && guard++ < 4096) {
                    if (THING_GET_TYPE(thing) == THING_TYPE_GROUP &&
                        (int)THING_GET_INDEX(thing) == wanted) {
                        if (outX)
                            *outX = x;
                        if (outY)
                            *outY = y;
                        if (outCells)
                            *outCells = state->world.things->groups[wanted].cells;
                        return map;
                    }
                    thing = F0512_DUNGEON_GetThingNext_Compat(state->world.things, thing);
                }
            }
    return -1;
}

#define REQUIRE(x, msg)                                                                            \
    do {                                                                                           \
        if (!(x)) {                                                                                \
            fprintf(stderr, "FAIL %s\n", msg);                                                     \
            goto done;                                                                             \
        }                                                                                          \
    } while (0)
int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    struct stat st;
    if (!archive || stat(archive, &st)) {
        puts("SKIP authentic PC34 archive missing");
        return 77;
    }
    M11_GameViewState state;
    int result = 1, slot = -1, box, x, y, w, h;
    M11_GameView_Init(&state);
    REQUIRE(M11_GameView_StartDm1(&state, archive), "startup");
    /* Controlled pose at the authentic C127 approach; original text20 and
     * Rabbit's Foot junk3 remain unchanged in the original dungeon chain. */
    state.world.party.mapIndex = 0;
    state.world.party.mapX = 14;
    state.world.party.mapY = 6;
    state.world.party.direction = 2;
    state.world.partyMapIndex = 0;
    state.world.newPartyMapIndex = 0;
    REQUIRE(click(&state, 112, 83) && state.candidateMirrorOrdinal == 7, "Boris C127");
    REQUIRE(click(&state, 130, 115) && state.world.party.championCount == 1, "Boris C040 accept");
    REQUIRE(luck(&state, 40), "source Boris clamp30 plus real Rabbit'sFoot10");
    for (int i = 0; i < CHAMPION_SLOT_COUNT; ++i)
        if (state.world.party.champions[0].inventory[i] == 0x2803)
            slot = i;
    REQUIRE(slot >= 0 && owners(&state, 0x2803) == 1,
            "original Rabbit'sFoot unique inventory owner");
    REQUIRE(click(&state, 54, 14) && state.inventoryPanelActive, "open inventory pointer");
    box = M11_GameView_GetV1InventorySourceSlotBoxForChampionSlot(slot);
    REQUIRE(box >= 8 && box < 38 &&
                M11_GameView_GetV1InventorySourceSlotBoxZone(box, &x, &y, &w, &h),
            "original source slot zone");
    REQUIRE(click(&state, x + w / 2, 33 + y + h / 2), "pointer unequip original foot");
    REQUIRE(luck(&state, 30) && DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == 0x2803 &&
                owners(&state, 0x2803) == 1,
            "unequip removes bonus exactly once");
    REQUIRE(click(&state, x + w / 2, 33 + y + h / 2), "pointer reequip original foot");
    REQUIRE(luck(&state, 40) &&
                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == THING_NONE &&
                owners(&state, 0x2803) == 1,
            "reequip restores bonus exactly once");
    REQUIRE(click(&state, 54, 14) && !state.inventoryPanelActive, "close inventory pointer");
    state.world.party.champions[0].hp.current = 0;
    M11_GameView_ProbeCheckPartyDeath(&state);
    REQUIRE(luck(&state, 30) && state.world.party.champions[0].inventory[slot] == THING_NONE &&
                owners(&state, 0x2803) == 1,
            "F0319 drops real foot and removes bonus once");
    for (int i = 0; i < 8; ++i) {
        M11_GameView_ProbeCheckPartyDeath(&state);
        (void)M11_GameView_AdvanceIdleTick(&state);
    }
    REQUIRE(luck(&state, 30) && owners(&state, 0x2803) == 1,
            "repeated death observers do not subtract again");
    puts("PASS authentic Boris pointer equipment and controlled F0319 modifier lifecycle");
    result = 0;
done:
    M11_GameView_Shutdown(&state);
    return result;
}
