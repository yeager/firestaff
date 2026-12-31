/* Action area, melee immunity, map edge and flask rules of PC 3.4 I34E:
 * MENU.C F0388/F0390/F0391/F0408, GROUP.C F0190, DUNGEON.C F0151. */
#include "m11_game_view.h"
#include "dm1_v1_action_xp_graphic560_pc34_compat.h"
#include "memory_combat_pc34_compat.h"
#include "memory_movement_pc34_compat.h"

#include <stdio.h>
#include <string.h>

static int failures;
#define CHECK(condition, text) do { if (!(condition)) { \
    fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, text); ++failures; } } while (0)

static struct DungeonThings_Compat things;

static void start(M11_GameViewState *state)
{
    struct ChampionState_Compat *champion;
    memset(state, 0, sizeof(*state));
    memset(&things, 0, sizeof(things));
    M11_GameView_Init(state);
    things.loaded = 1;
    state->active = 1;
    state->world.things = &things;
    state->world.gameTick = 100u;
    state->world.masterRng.seed = 1u;
    state->world.party.championCount = 1;
    champion = &state->world.party.champions[0];
    champion->present = 1;
    champion->hp.current = champion->hp.maximum = 100;
    champion->stamina.current = champion->stamina.maximum = 1000;
    champion->mana.current = champion->mana.maximum = 100;
    champion->food = champion->water = 2048;
    champion->maxLoad = 420;
    champion->attributes[CHAMPION_ATTR_WISDOM] = 200;
    for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot)
        champion->inventory[slot] = THING_NONE;
}

static M11_GameInputResult click(M11_GameViewState *state, int zone)
{
    int x = 0, y = 0, w = 0, h = 0;
    if (zone < 0) (void)M11_GameView_GetV1ActionPassZone(&x, &y, &w, &h);
    else if (zone == 9) (void)M11_GameView_GetV1ActionIconCellZone(0, &x, &y, &w, &h);
    else (void)M11_GameView_GetV1ActionMenuRowZone(zone, &x, &y, &w, &h);
    return M11_GameView_HandlePointer(state, x + w / 2, y + h / 2, 1);
}

int main(void)
{
    static M11_GameViewState state;

    /* PASS closes the menu; the icons answer on the next tick. */
    start(&state);
    (void)click(&state, 9);
    CHECK(state.actingChampionOrdinal == 1, "the icon opens the action menu");
    (void)click(&state, -1);
    CHECK(state.actingChampionOrdinal == 0, "PASS closes the action menu");
    (void)click(&state, 9);
    CHECK(state.actingChampionOrdinal == 0, "the icons do not answer before the next tick");
    (void)M11_GameView_AdvanceIdleTick(&state);
    (void)click(&state, 9);
    CHECK(state.actingChampionOrdinal == 1, "the icons answer on the next tick");

    /* A menu that was open when the champion cast a spell still works. */
    {
        const int stamina = state.world.party.champions[0].stamina.current;
        state.actionDisabledTicks[0] = 5u;
        (void)click(&state, 2); /* War Cry */
        CHECK(state.actingChampionOrdinal == 0, "the action closes the menu");
        CHECK(state.world.party.champions[0].stamina.current < stamina,
              "the disabled bit does not stop an open menu");
    }

    /* A result takes one more tick, and leftovers never lock the icons. */
    start(&state);
    state.dm1ActionResultG0513 = 12;
    state.dm1ActionIconsTick = state.world.gameTick + 2u;
    (void)click(&state, 9);
    CHECK(state.actingChampionOrdinal == 0, "the icons wait for the damage picture");
    (void)M11_GameView_AdvanceIdleTick(&state);
    (void)click(&state, 9);
    CHECK(state.actingChampionOrdinal == 0, "the damage picture is shown for a tick");
    (void)M11_GameView_AdvanceIdleTick(&state);
    (void)click(&state, 9);
    CHECK(state.actingChampionOrdinal == 1, "the icons return after the picture");
    start(&state);
    state.dm1ActionIconsTick = state.world.gameTick + 5000u;
    (void)click(&state, 9);
    CHECK(state.actingChampionOrdinal == 1, "a leftover from another game is ignored");

    /* A potion without a flask keeps the runes and lets no time pass. */
    {
        int kept = 0;
        for (unsigned seed = 1; seed <= 16u; ++seed) {
            start(&state);
            state.world.masterRng.seed = seed * 7919u;
            state.spellBuffer.runeCount = 2;
            state.spellBuffer.runes[0] = 96;  /* Lo */
            state.spellBuffer.runes[1] = 103; /* Vi */
            (void)M11_GameView_CastSpell(&state);
            CHECK(state.world.gameTick == 100u, "a failed spell takes no time");
            kept += state.spellBuffer.runeCount == 2;
        }
        CHECK(kept > 8, "the runes stay when the flask is missing");
    }

    /* Defense 255 */
    for (int type = 0; type < 27; ++type) {
        const int immune = type == 23 || type == 25 || type == 26;
        struct DungeonGroup_Compat group;
        struct CombatResult_Compat hit;
        int outcome = -1;
        memset(&group, 0, sizeof(group));
        memset(&hit, 0, sizeof(hit));
        group.creatureType = (unsigned char)type;
        group.health[0] = 100;
        hit.damageApplied = 30;
        CHECK(F0738_COMBAT_ApplyDamageToGroup_Compat(&hit, &group, 0, &outcome) &&
              outcome == COMBAT_OUTCOME_KILLED_NO_CREATURES &&
              group.health[0] == (immune ? 100 : 70), "only Defense 255 is immune");
    }

    /* The edge of the map is a wall. */
    {
        struct DungeonDatState_Compat dungeon;
        struct DungeonMapDesc_Compat map;
        struct DungeonMapTiles_Compat tiles;
        struct PartyState_Compat party;
        struct MovementResult_Compat result;
        unsigned char square = 0x20; /* corridor */
        memset(&dungeon, 0, sizeof(dungeon));
        memset(&map, 0, sizeof(map));
        memset(&tiles, 0, sizeof(tiles));
        memset(&party, 0, sizeof(party));
        memset(&result, 0, sizeof(result));
        map.width = map.height = 1;
        tiles.squareData = &square;
        tiles.squareCount = 1;
        dungeon.header.mapCount = 1;
        dungeon.maps = &map;
        dungeon.tiles = &tiles;
        dungeon.loaded = dungeon.tilesLoaded = 1;
        CHECK(!F0702_MOVEMENT_TryMove_Compat(&dungeon, &party, MOVE_FORWARD, &result) &&
              result.resultCode == MOVE_BLOCKED_WALL, "a step off the map meets a wall");
    }

    if (!failures) puts("PASS action area, immunity, map edge and flask rules");
    return failures != 0;
}
