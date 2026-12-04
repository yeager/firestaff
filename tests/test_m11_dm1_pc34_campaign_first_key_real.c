/* Natural PC34 HoC -> mummy -> first Gold Key campaign prefix.
 * Original records: Greatstone dm_pc_34/dungeon.dat/map_2.html, local map1
 * coordinates (DMWeb atlas uses Y+14). No pose, dungeon or stat edits.
 * ReDMCSB COMMAND.C:2155 -> CLIKMENU.C F0366; CLIKVIEW.C:437 -> F0275;
 * MOVESENS.C F0275:1527-1531 consumes C004/C011/C017 with Next=NONE. */
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "m11_game_view.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "menu_input_m12.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
static unsigned char frame[320 * 200];
static void idle(M11_GameViewState *s, int n)
{
    while (n-- > 0)
        (void)M11_GameView_AdvanceIdleTick(s);
}
static int input(M11_GameViewState *s, M12_MenuInput i)
{
    int r = M11_GameView_HandleInput(s, i);
    idle(s, 5);
    return r != M11_GAME_INPUT_IGNORED;
}
static int click(M11_GameViewState *s, int x, int y)
{
    M11_GameView_Draw(s, frame, 320, 200);
    return M11_GameView_HandlePointerButton(s, x, y, M11_DM1_MOUSE_MASK_LEFT) !=
           M11_GAME_INPUT_IGNORED;
}
static int pose(M11_GameViewState *s, int m, int x, int y, int d)
{
    if (s->world.party.mapIndex == m && s->world.party.mapX == x && s->world.party.mapY == y &&
        s->world.party.direction == d)
        return 1;
    fprintf(stderr, "pose expected %d:%d,%d,%d actual %d:%d,%d,%d\n", m, x, y, d,
            s->world.party.mapIndex, s->world.party.mapX, s->world.party.mapY,
            s->world.party.direction);
    return 0;
}
static unsigned short head(M11_GameViewState *s, int m, int x, int y)
{
    return F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon, s->world.things, m, x, y);
}
static int chain_has(M11_GameViewState *s, int m, int x, int y, unsigned short wanted)
{
    unsigned short t = head(s, m, x, y);
    for (int g = 0; g < 2048 && t != THING_NONE && t != THING_ENDOFLIST; ++g) {
        if ((t & 0x3fff) == (wanted & 0x3fff))
            return 1;
        t = F0512_DUNGEON_GetThingNext_Compat(s->world.things, t);
    }
    return 0;
}
static int key_owner_count(const M11_GameViewState *state, unsigned short key)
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

#define REQUIRE(x, msg)                                                                            \
    do {                                                                                           \
        if (!(x)) {                                                                                \
            fprintf(stderr, "FAIL %s tick%u hp%u\n", msg, state.world.gameTick,                    \
                    state.world.party.champions[0].hp.current);                                    \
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
    int result = 1;
    M11_GameView_Init(&state);
    REQUIRE(M11_GameView_StartDm1(&state, archive), "startup");
    static const M12_MenuInput route_to_c127[] = {
        M12_MENU_INPUT_UP,          M12_MENU_INPUT_UP,          M12_MENU_INPUT_UP,
        M12_MENU_INPUT_UP,          M12_MENU_INPUT_UP,          M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_DOWN,
        M12_MENU_INPUT_DOWN,        M12_MENU_INPUT_DOWN,        M12_MENU_INPUT_DOWN,
        M12_MENU_INPUT_DOWN,        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_UP,          M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_UP,          M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_DOWN,        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_TURN_RIGHT,
        M12_MENU_INPUT_TURN_RIGHT};
    static const M12_MenuInput route_to_scroll[] = {
        M12_MENU_INPUT_DOWN,        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_DOWN,        M12_MENU_INPUT_DOWN,
        M12_MENU_INPUT_DOWN,        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_DOWN,        M12_MENU_INPUT_DOWN,        M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_DOWN,        M12_MENU_INPUT_DOWN,
        M12_MENU_INPUT_DOWN,        M12_MENU_INPUT_DOWN,        M12_MENU_INPUT_DOWN,
        M12_MENU_INPUT_DOWN};
    idle(&state, 5);
    for (size_t i = 0; i < sizeof(route_to_c127) / sizeof(*route_to_c127); ++i)
        REQUIRE(input(&state, route_to_c127[i]), "HoC input");
    REQUIRE(click(&state, 112, 83) && state.candidateMirrorOrdinal == 5, "original C127 candidate");
    REQUIRE(click(&state, 130, 115) && state.world.party.championCount == 1, "C040 recruit");
    for (size_t i = 0; i < sizeof(route_to_scroll) / sizeof(*route_to_scroll); ++i)
        REQUIRE(input(&state, route_to_scroll[i]), "HoC plate route");
    REQUIRE(pose(&state, 0, 4, 15, 0), "HoC exit approach");
    REQUIRE(input(&state, M12_MENU_INPUT_UP) && input(&state, M12_MENU_INPUT_TURN_LEFT),
            "approach torch");
    REQUIRE(click(&state, 112, 82) &&
                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == 0x5463,
            "authentic wall torch");
    REQUIRE(click(&state, 54, 14) && state.inventoryPanelActive, "inventory open");
    {
        int x, y, w, h;
        REQUIRE(M11_GameView_GetV1InventorySourceSlotBoxZone(9, &x, &y, &w, &h) &&
                    click(&state, x + w / 2, 33 + y + h / 2),
                "equip torch");
    }
    REQUIRE(click(&state, 54, 14) && !state.inventoryPanelActive, "inventory close");
    REQUIRE(input(&state, M12_MENU_INPUT_TURN_LEFT) && input(&state, M12_MENU_INPUT_UP) &&
                input(&state, M12_MENU_INPUT_TURN_RIGHT) &&
                input(&state, M12_MENU_INPUT_TURN_RIGHT),
            "return stair approach");
    REQUIRE(pose(&state, 0, 4, 15, 0), "stair approach restored by inputs");
    {
        static const M12_MenuInput route[] = {
            M12_MENU_INPUT_STRAFE_LEFT,  M12_MENU_INPUT_UP,           M12_MENU_INPUT_STRAFE_RIGHT,
            M12_MENU_INPUT_STRAFE_RIGHT, M12_MENU_INPUT_STRAFE_RIGHT, M12_MENU_INPUT_TURN_RIGHT,
            M12_MENU_INPUT_TURN_RIGHT};
        for (size_t i = 0; i < sizeof(route) / sizeof(*route); ++i)
            REQUIRE(input(&state, route[i]), "stairs to firstdoor");
    }
    REQUIRE(click(&state, 167, 81), "firstdoor button");
    idle(&state, 8);
    REQUIRE(input(&state, M12_MENU_INPUT_UP), "firstdoor passage");
    REQUIRE(pose(&state, 1, 6, 1, 2), "mummy approach");
    for (int attempts = 0; attempts < 120 && state.world.things->groups[169].health[0];
         ++attempts) {
        int x, y, w, h;
        unsigned char actions[3];
        while (state.actionDisabledTicks[0] > 0 && !state.partyDead)
            idle(&state, 1);
        REQUIRE(!state.partyDead && !state.world.partyDead, "survive real mummy fight");
        REQUIRE(M11_GameView_GetV1ActionIconCellZone(0, &x, &y, &w, &h) &&
                    click(&state, x + w / 2, y + h / 2) &&
                    M11_GameView_GetActingActionIndices(&state, actions),
                "open real actions");
        REQUIRE(M11_GameView_GetV1ActionMenuRowZone(0, &x, &y, &w, &h) &&
                    click(&state, x + w / 2, y + h / 2),
                "real attack");
        idle(&state, 5);
    }
    REQUIRE(state.world.things->groups[169].health[0] == 0 && !state.partyDead,
            "mummy killed without stat edits");
    puts("PASS original mummy killed through action menu");
    REQUIRE(input(&state, M12_MENU_INPUT_TURN_RIGHT) && input(&state, M12_MENU_INPUT_TURN_RIGHT) &&
                input(&state, M12_MENU_INPUT_UP),
            "return north");
    REQUIRE(pose(&state, 1, 6, 0, 0), "map1 north passage");
    REQUIRE(input(&state, M12_MENU_INPUT_TURN_LEFT), "face west");
    for (int i = 0; i < 4; ++i)
        REQUIRE(input(&state, M12_MENU_INPUT_UP), "walk to west buttondoor");
    REQUIRE(pose(&state, 1, 2, 0, 3) && click(&state, 167, 81), "west door button");
    idle(&state, 8);
    REQUIRE(input(&state, M12_MENU_INPUT_UP) && input(&state, M12_MENU_INPUT_UP) &&
                input(&state, M12_MENU_INPUT_TURN_LEFT) && input(&state, M12_MENU_INPUT_UP),
            "gold key approach");
    REQUIRE(pose(&state, 1, 0, 1, 2) && chain_has(&state, 1, 0, 2, 0xa854) &&
                key_owner_count(&state, 0xa854) == 1,
            "source key remains on its original floor");
    M11_GameView_Draw(&state, frame, 320, 200);
    {
        M11_Dm1FloorItemHostPresentationReceipt r;
        M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
        REQUIRE(r.valid && r.floorItemLane &&
                    click(&state, r.destinationX + r.destinationW / 2,
                          r.destinationY + r.destinationH / 2),
                "pointer picks rendered gold key");
    }
    REQUIRE(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == 0xa854 &&
                !chain_has(&state, 1, 0, 2, 0xa854) && key_owner_count(&state, 0xa854) == 1 &&
                M11_GameView_GetObjectIconIndexForThing(&state, 0xa854) == 184,
            "unique source key transferred floor to hand");
    REQUIRE(input(&state, M12_MENU_INPUT_UP) && pose(&state, 1, 0, 2, 2), "keyhole approach");
    {
        unsigned char *raw = state.world.things->rawThingData[10] + 4 * 0x54;
        REQUIRE(raw[0] == 0xfe && raw[1] == 0xff &&
                    state.world.things->junks[0x54].next == THING_ENDOFLIST,
                "held source key raw+decoded remains allocated before use");
    }
    REQUIRE(click(&state, 112, 82), "C004 goldkey use");
    idle(&state, 12);
    REQUIRE(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == THING_NONE,
            "key consumed from hand");
    {
        unsigned char *raw = state.world.things->rawThingData[10] + 4 * 0x54;
        REQUIRE(raw[0] == 0xff && raw[1] == 0xff &&
                    state.world.things->junks[0x54].next == THING_NONE,
                "consumed key raw+decoded NextNONE");
    }
    REQUIRE(!chain_has(&state, 1, 0, 2, 0xa854) && key_owner_count(&state, 0xa854) == 0,
            "consumed key has no floor/hand/inventory owner");
    REQUIRE((state.world.dungeon->tiles[1].squareData[1 * state.world.dungeon->maps[1].height + 3] &
             7) == 0,
            "C004 original target door fully open");
    REQUIRE(input(&state, M12_MENU_INPUT_TURN_LEFT) && input(&state, M12_MENU_INPUT_UP) &&
                input(&state, M12_MENU_INPUT_TURN_RIGHT) && input(&state, M12_MENU_INPUT_UP) &&
                pose(&state, 1, 1, 3, 2),
            "pass original goldkey door");
    puts("PASS natural HoC/torch/stairs/mummy/goldkey/locked-door campaign prefix");
    result = 0;
done:
    M11_GameView_Shutdown(&state);
    return result;
}
