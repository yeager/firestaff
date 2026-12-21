/* CLIKMENU.C:237-255 spends stamina before F0267. At 330-346,
 * F0310 calls F0309 again using the resulting stamina. This synthetic
 * fixture exercises the public movement route without original game data. */
#include "m11_game_view.h"
#include "memory_dungeon_dat_pc34_compat.h"

#include <stdio.h>
#include <string.h>

static int run_case(int firstOperandFirst, int expectedMax, int expectedTicks)
{
    static M11_GameViewState view;
    struct DungeonDatState_Compat dungeon = {0};
    struct DungeonMapDesc_Compat map = {0};
    struct DungeonMapTiles_Compat tiles = {0};
    struct DungeonThings_Compat things = {0};
    unsigned char squares[9];
    unsigned char containers[6 * 8] = {0};
    int ok = 1;

    memset(&view, 0, sizeof(view));
    M11_GameView_Init(&view);
    memset(squares, DUNGEON_ELEMENT_CORRIDOR << 5, sizeof(squares));
    map.width = map.height = 3;
    tiles.squareData = squares;
    tiles.squareCount = 9;
    dungeon.loaded = dungeon.tilesLoaded = 1;
    dungeon.header.mapCount = 1;
    dungeon.maps = &map;
    dungeon.tiles = &tiles;
    things.loaded = 1;
    things.containerCount = things.thingCounts[THING_TYPE_CONTAINER] = 6;
    things.rawThingData[THING_TYPE_CONTAINER] = containers;
    for (int i = 0; i < 6; ++i) {
        /* Empty native containers each weigh 50. */
        containers[i * 8 + 2] = 0xfe;
        containers[i * 8 + 3] = 0xff;
    }
    view.active = 1;
    view.sourceKind = M11_GAME_SOURCE_DIRECT_DUNGEON;
    strcpy(view.sourceId, "dm1");
    view.world.dungeon = &dungeon;
    view.world.things = &things;
    view.world.pc34F0306FirstOperandFirst = firstOperandFirst;
    view.world.party.mapIndex = view.world.partyMapIndex = 0;
    view.world.party.mapX = 1;
    view.world.party.mapY = 2;
    view.world.party.direction = DIR_NORTH;
    view.world.party.championCount = 1;
    struct ChampionState_Compat* champ = &view.world.party.champions[0];
    champ->present = 1;
    champ->hp.current = champ->hp.maximum = 100;
    champ->stamina.current = 50;
    champ->stamina.maximum = 100;
    champ->attributes[CHAMPION_ATTR_STRENGTH] = 40;
    for (int i = 0; i < CHAMPION_SLOT_COUNT; ++i) champ->inventory[i] = THING_NONE;
    for (int i = 0; i < 6; ++i)
        champ->inventory[CHAMPION_SLOT_BACKPACK_1 + i] = (THING_TYPE_CONTAINER << 10) | i;

    if (M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP) == M11_GAME_INPUT_IGNORED ||
        view.world.party.mapY != 1 || champ->load != 300 ||
        champ->stamina.current != 47 || champ->maxLoad != expectedMax ||
        view.lastDm1V1MovementPipelineResult.core.timing.disabledMovementTicks != expectedTicks) {
        fprintf(stderr, "FAIL operand=%d y=%d load=%u stamina=%u max=%u ticks=%d\n",
            firstOperandFirst, view.world.party.mapY, champ->load,
            champ->stamina.current, champ->maxLoad,
            view.lastDm1V1MovementPipelineResult.core.timing.disabledMovementTicks);
        ok = 0;
    }
    /* The fixture borrows all world storage. */
    M11_Audio_Shutdown(&view.audioState);
    return ok;
}

int main(void)
{
    /* PC34's operand order gives 610, while Atari's gives 410.
     * The old pre-step limit (420) incorrectly yields 3 ticks for PC34. */
    int ok = run_case(0, 610, 2);
    ok &= run_case(1, 410, 3);
    return ok ? 0 : 1;
}
