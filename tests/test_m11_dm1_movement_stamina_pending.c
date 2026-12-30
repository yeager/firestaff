/* Synthetic source gate for F0325 -> F0321 -> F0320. A blocked move
 * spends stamina without ending the open input phase. */
#include "m11_game_view.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "memory_tick_orchestrator_pc34_compat.h"

#include <stdio.h>
#include <string.h>

/* Stamina debt 2 >> 1 is one point. CLIKMENU.C F0366:294 adds the bump:
 * F0321 scales attack 1 of type C2_ATTACK_SELF by (130 - defense) / 64,
 * which is two points without armour. */
enum { BLOCKED_STEP_DAMAGE = 3 };

static int run_case(int existingPhysicalDamage)
{
    static M11_GameViewState view;
    struct DungeonDatState_Compat dungeon = {0};
    struct DungeonMapDesc_Compat map = {0};
    struct DungeonMapTiles_Compat tiles = {0};
    struct DungeonThings_Compat things = {0};
    struct TickResult_Compat result = {0};
    unsigned char squares[9];
    int ok = 1;

    memset(&view, 0, sizeof(view));
    M11_GameView_Init(&view);
    memset(squares, DUNGEON_ELEMENT_CORRIDOR << 5, sizeof(squares));
    squares[1 * 3 + 1] = DUNGEON_ELEMENT_WALL << 5;
    map.width = map.height = 3;
    tiles.squareData = squares;
    tiles.squareCount = 9;
    dungeon.loaded = dungeon.tilesLoaded = 1;
    dungeon.header.mapCount = 1;
    dungeon.maps = &map;
    dungeon.tiles = &tiles;
    things.loaded = 1;
    view.active = 1;
    view.sourceKind = M11_GAME_SOURCE_DIRECT_DUNGEON;
    strcpy(view.sourceId, "dm1");
    view.world.dungeon = &dungeon;
    view.world.things = &things;
    view.world.party.mapIndex = view.world.partyMapIndex = 0;
    view.world.party.mapX = 1;
    view.world.party.mapY = 2;
    view.world.party.direction = DIR_NORTH;
    view.world.party.championCount = 1;
    struct ChampionState_Compat* champ = &view.world.party.champions[0];
    champ->present = 1;
    champ->hp.current = champ->hp.maximum = 100;
    champ->stamina.current = 0;
    champ->stamina.maximum = 100;
    champ->attributes[CHAMPION_ATTR_STRENGTH] = 40;
    for (int i = 0; i < CHAMPION_SLOT_COUNT; ++i) champ->inventory[i] = THING_NONE;
    /* Two empty containers weigh 100, costing two stamina at this limit. */
    unsigned char containers[16] = {0, 0, 0xfe, 0xff, 0, 0, 0, 0,
                                    0, 0, 0xfe, 0xff, 0, 0, 0, 0};
    things.containerCount = things.thingCounts[THING_TYPE_CONTAINER] = 2;
    things.rawThingData[THING_TYPE_CONTAINER] = containers;
    champ->inventory[CHAMPION_SLOT_BACKPACK_1] = THING_TYPE_CONTAINER << 10;
    champ->inventory[CHAMPION_SLOT_BACKPACK_2] = (THING_TYPE_CONTAINER << 10) | 1;
    if (existingPhysicalDamage) {
        view.world.pendingChampionCombat[0].damageApplied = 4;
        view.world.pendingChampionCombat[0].outcome = COMBAT_OUTCOME_HIT_DAMAGE;
        view.world.pendingChampionCombatTargetReceipt[0] = 0x100;
    }
    (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP);
    if (!view.lastDm1V1MovementPipelineResult.core.movementBlocked ||
        champ->stamina.current != 0 || champ->hp.current != 100 ||
        view.world.pendingChampionCombat[0].damageApplied != BLOCKED_STEP_DAMAGE + 4 * existingPhysicalDamage ||
        (!!(view.world.pendingChampionCombatTargetReceipt[0] & 0x200)) == existingPhysicalDamage) {
        fprintf(stderr, "FAIL physical=%d blocked=%d hp=%u pending=%d receipt=%x\n",
            existingPhysicalDamage, view.lastDm1V1MovementPipelineResult.core.movementBlocked,
            champ->hp.current, view.world.pendingChampionCombat[0].damageApplied,
            view.world.pendingChampionCombatTargetReceipt[0]);
        ok = 0;
    }
    F0889_ORCH_ApplyPendingDamage_Compat(&view.world, &result);
    if (champ->hp.current != 100 - BLOCKED_STEP_DAMAGE - 4 * existingPhysicalDamage ||
        view.world.pendingChampionCombat[0].damageApplied != 0) ok = 0;
    M11_Audio_Shutdown(&view.audioState);
    return ok;
}

int main(void)
{
    int ok = run_case(0);
    ok &= run_case(1);
    return ok ? 0 : 1;
}
