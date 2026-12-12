/* ReDMCSB MENU.C F0407:1308-1319 -> SOUND.C F0064 delayed C20 receipt. */
#include "m11_game_view.h"
#include "dm1_v1_action_xp_graphic560_pc34_compat.h"
#include "dm1_v1_event_timer_pc34_compat.h"
#include "dm1_v1_skill_experience_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"

#include <assert.h>
#include <string.h>

/* These M10 entry points are deliberately declared only in this test.
 * M11 has private wrappers with the same names, so they cannot be added
 * to a shared public header without changing those wrappers. */
extern void DM1_V1_F0407_ClearRemovedChampionActionReceiptsPc34Compat(
    struct GameWorld_Compat* world, int championIndex);
extern int DM1_V1_F0330_ScheduleEnableChampionActionPc34Compat(
    struct GameWorld_Compat* world, int championIndex, int ticks);
extern int DM1_V1_F0407_MarkPendingThrowActionHandPc34Compat(
    struct GameWorld_Compat* world, int championIndex);

static unsigned short make_thing(int type, int index)
{
    return (unsigned short)(((type & 0x0f) << 10) | (index & 0x03ff));
}

static unsigned char square_for_test(int elementType, int attributes)
{
    return (unsigned char)(((elementType & 0x07) << 5) | (attributes & 0x1f));
}

int main(void)
{
    M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    struct DungeonThings_Compat things;
    struct DungeonWeapon_Compat weapons[1];
    struct DungeonDoor_Compat doors[1];
    unsigned char squareData[9];
    unsigned short squareFirstThings[1];
    unsigned short columns[3] = {0, 0, 1};
    unsigned char rawWeapons[4];
    unsigned char rawDoors[4];
    unsigned char actions[3];
    int swingRow = -1;
    (void)swingRow;
    int i;
    int sawNativeC20 = 0;
    (void)sawNativeC20;
    int sawHistoricC11 = 0;
    (void)sawHistoricC11;
    int sawSoundAfterStaleC11 = 0;
    (void)sawSoundAfterStaleC11;
    int sawActionEnabledAfterPartyCellMove = 0;
    (void)sawActionEnabledAfterPartyCellMove;
    int sawSoundAfterPartyCellMove = 0;
    (void)sawSoundAfterPartyCellMove;
    uint32_t historicC11FireAtTick = 0u;
    struct TickResult_Compat dispatchResult;
    struct ChampionState_Compat reRecruitedChampion;
    struct TimelineEvent_Compat forgedOwnerC04;
    struct TimelineEvent_Compat movedOwnerC04;
    struct TimelineEvent_Compat genuineC20;
    uint32_t commandTick;
    int sawSouthDoor = 0;

    memset(&state, 0, sizeof(state));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(&things, 0, sizeof(things));
    memset(weapons, 0, sizeof(weapons));
    memset(doors, 0, sizeof(doors));
    memset(squareData, 0, sizeof(squareData));
    memset(squareFirstThings, 0, sizeof(squareFirstThings));
    M11_GameView_Init(&state);
    /* Declared compact I34E component: no media/native-boot claim. */
    state.sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
    strcpy(state.sourceId, "dm1");
    strcpy(state.bootAssetMd5, "fa6b1aa29e191418713bf2cda93d962e");
    dungeon.loaded = 1;
    dungeon.header.mapCount = 1;
    dungeon.header.squareFirstThingCount = 1;
    dungeon.header.thingCounts[THING_TYPE_DOOR] = 1;
    dungeon.header.thingCounts[THING_TYPE_WEAPON] = 1;
    dungeon.columnsCumulativeSquareFirstThingCount = columns;
    dungeon.dungeonColumnCount = 3;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.tilesLoaded = 1;
    maps[0].width = 3;
    maps[0].height = 3;
    maps[0].doorSet0 = 1;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    for (i = 0; i < 9; ++i)
        squareData[i] = square_for_test(DUNGEON_ELEMENT_CORRIDOR, 0);
    squareData[(1 * 3) + 2] = square_for_test(
        DUNGEON_ELEMENT_DOOR, DUNGEON_SQUARE_MASK_THING_LIST | 4);
    squareFirstThings[0] = make_thing(THING_TYPE_DOOR, 0);
    weapons[0].next = THING_ENDOFLIST;
    weapons[0].type = 2; /* ActionSet 5 includes SWING. */
    /* MEDIA016 raw Next/Type; the inventory weapon is not a floor owner. */
    rawWeapons[0] = 0xfe;
    rawWeapons[1] = 0xff;
    rawWeapons[2] = 2;
    rawWeapons[3] = 0;
    rawDoors[0] = 0xfe;
    rawDoors[1] = 0xff;
    rawDoors[2] = 0;
    rawDoors[3] = 1; /* MeleeDestructible bit8, matching typed row. */
    doors[0].next = THING_ENDOFLIST;
    doors[0].type = 0;
    doors[0].meleeDestructible = 1;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.weapons = weapons;
    things.weaponCount = things.thingCounts[THING_TYPE_WEAPON] = 1;
    things.rawThingData[THING_TYPE_WEAPON] = rawWeapons;
    things.doors = doors;
    things.doorCount = things.thingCounts[THING_TYPE_DOOR] = 1;
    things.rawThingData[THING_TYPE_DOOR] = rawDoors;
    state.world.dungeon = &dungeon;
    state.world.things = &things;
    assert(F0881_WORLD_InitDefault_Compat(&state.world, 1));
    assert(state.world.dungeon == &dungeon && state.world.things == &things);
    assert(F0720_TIMELINE_Init_Compat(&state.world.timeline, 7u));
    state.active = 1;
    state.world.gameTick = 7u;
    for (int c = 0; c < CHAMPION_MAX_PARTY; ++c) {
        state.world.party.champions[c].present = 0;
        for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot)
            state.world.party.champions[c].inventory[slot] = THING_NONE;
    }
    state.world.party.championCount = 1;
    state.world.party.mapIndex = 0;
    state.world.partyMapIndex = 0;
    state.world.party.mapX = 1;
    state.world.party.mapY = 1;
    state.world.party.direction = 1; /* Party faces east. */
    state.world.party.activeChampionIndex = 0;
    state.world.party.champions[0].present = 1;
    state.world.party.champions[0].hp.current = 100;
    state.world.party.champions[0].hp.maximum = 100;
    state.world.party.champions[0].stamina.current = 100;
    state.world.party.champions[0].stamina.maximum = 100;
    state.world.party.champions[0].food = 2048;
    state.world.party.champions[0].water = 2048;
    state.world.party.champions[0].actionIndex = 0xffu;
    state.world.party.champions[0].name[0] = 'H';
    state.world.party.champions[0].name[1] = 'A';
    state.world.party.champions[0].name[2] = 'L';
    state.world.party.champions[0].name[3] = 'K';
    state.world.party.champions[0].direction = 2; /* Champion faces south. */
    state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY] = 100;
    state.world.party.champions[0].attributes[CHAMPION_ATTR_VITALITY] = 100;
    state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        make_thing(THING_TYPE_WEAPON, 0);
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_FIGHTER].experience = 500;
    state.world.lifecycle.champions[0]
        .skills20[DM1_SKILL_IDX_SWING].experience = 500;

    assert(state.world.timeline.nowTick == state.world.gameTick);
    memset(&genuineC20, 0, sizeof(genuineC20));
    commandTick = state.world.gameTick;

    assert(M11_GameView_SetActingChampion(&state, 0) == 1);
    assert(M11_GameView_GetActingActionIndices(&state, actions) == 1);
    for (i = 0; i < 3; ++i) {
        if (actions[i] == DM1_ACTION_SWING) {
            swingRow = i;
            break;
        }
    }
    assert(swingRow >= 0);
    assert(M11_GameView_TriggerActionRow(&state, swingRow) == 1);

    for (i = 0; i < state.world.timeline.count; ++i) {
        const struct TimelineEvent_Compat *event =
            &state.world.timeline.events[i];
        if (event->kind == TIMELINE_EVENT_PLAY_SOUND &&
            event->mapIndex == 0 && event->mapX == 1 && event->mapY == 1 &&
            event->fireAtTick == commandTick + 1u) {
            assert(event->aux0 == DM1_SND_WOODEN_THUD);
            assert(event->aux1 == DM1_SND_WOODEN_THUD);
            assert(event->aux2 == DM1_EVENT_PLAY_SOUND);
            assert(event->aux3 == DM1_ATARI_C20_RECEIPT);
            assert(event->aux4 == 10);
            assert(event->cell == 0);
            genuineC20 = *event;
            sawNativeC20 = 1;
        }
        if (event->kind == TIMELINE_EVENT_DOOR_DESTRUCTION) {
            assert(event->mapIndex == 0 && event->mapX == 1 && event->mapY == 2);
            assert(event->fireAtTick == commandTick + 2u);
            sawSouthDoor = 1;
        }
        if (event->kind == TIMELINE_EVENT_ENABLE_CHAMPION_ACTION &&
            event->aux0 == DM1_EVENT_ENABLE_CHAMPION_ACTION &&
            event->aux2 == DM1_EVENT_ENABLE_CHAMPION_ACTION &&
            event->aux4 == 0) {
            sawHistoricC11 = 1;
            historicC11FireAtTick = event->fireAtTick;
        }
    }
    assert(sawNativeC20 == 1);
    assert(sawHistoricC11 == 1 && sawSouthDoor == 1);
    /* MENU.C F0407:1312 disable6 is committed at command time T;
     * CHAMPION.C F0330:2233-2255 schedules T+6. F0391 TRUE closes
     * one source phase, so the returned UI mirror has five ticks left. */
    assert(historicC11FireAtTick == commandTick + 6u);
    assert(state.world.gameTick == commandTick + 1u);
    /* The compact queue keeps its last dispatch clock here; only native
     * End advances that mirror. Recovery uses authoritative World time. */
    assert(state.actionDisabledTicks[0] == historicC11FireAtTick - state.world.gameTick);
    /* MENU.C F0407:1312-1317 and :1620-1622 create this C04/C11 pair from
     * one valid action.  SOUND.C F0064 stores C04 as location/sound only,
     * while CHAMPION.C F0330 stores the champion in C11 Priority.  Losing
     * the original owner after C11's due tick consumes only C11 in
     * TIMELINE.C; the action's already-due C04 must still play.  Use the
     * real F0643 party-slot rollback rather than mutating count directly. */
    /* A second C04 due beside C11 cannot carry a champion owner: C20's
     * aux4 is SOUND_DATA.Priority.  This forged receipt substitutes owner
     * zero for F0407's source priority10, and must be consumed silently. */
    /* Explicit malformed timer control copied from the real C20: only
     * its claimed champion-owner priority is invalid, not its carrier. */
    forgedOwnerC04 = genuineC20;
    forgedOwnerC04.fireAtTick = historicC11FireAtTick;
    forgedOwnerC04.aux4 = 0; /* Claimed C11 owner, not C20 sound priority. */
    assert(F0721_TIMELINE_Schedule_Compat(
               &state.world.timeline, &forgedOwnerC04) == 1);
    /* C11 Priority is a champion ordinal, while C49 owns projectile slots.
     * Reset and reuse owner zero in two live projectile generations with
     * distinct launch/impact ticks: neither F0407 receipt may resolve
     * through either new projectile instance. */
    memset(&state.world.projectiles, 0, sizeof(state.world.projectiles));
    state.world.projectiles.count = 2;
    state.world.projectiles.entries[0].slotIndex = 0;
    state.world.projectiles.entries[0].reserved3 = 1;
    state.world.projectiles.entries[0].ownerKind = PROJECTILE_OWNER_CHAMPION;
    state.world.projectiles.entries[0].ownerIndex = 0;
    state.world.projectiles.entries[0].mapIndex = 0;
    state.world.projectiles.entries[0].mapX = 1;
    state.world.projectiles.entries[0].mapY = 2;
    state.world.projectiles.entries[0].launchedAtTick =
        (int)historicC11FireAtTick - 3;
    state.world.projectiles.entries[0].scheduledAtTick =
        (int)historicC11FireAtTick;
    state.world.projectiles.entries[1].slotIndex = 1;
    state.world.projectiles.entries[1].reserved3 = 1;
    state.world.projectiles.entries[1].ownerKind = PROJECTILE_OWNER_CHAMPION;
    state.world.projectiles.entries[1].ownerIndex = 0;
    state.world.projectiles.entries[1].mapIndex = 0;
    state.world.projectiles.entries[1].mapX = 2;
    state.world.projectiles.entries[1].mapY = 2;
    state.world.projectiles.entries[1].launchedAtTick =
        (int)historicC11FireAtTick - 1;
    state.world.projectiles.entries[1].scheduledAtTick =
        (int)historicC11FireAtTick + 2;
    reRecruitedChampion = state.world.party.champions[0];
    assert(F0643_PARTY_ClearChampionSlot_Compat(&state.world.party, 0) == 1);
    assert(state.world.party.championCount == 0);
    assert(state.world.party.champions[0].present == 0);
    assert(state.world.party.activeChampionIndex == -1);
    /* REVIVE.C F0282 C162 removes the candidate before a later mirror can
     * reuse the ordinal. TIMELINE.C C11 dispatches only its stored Priority,
     * so preserve no C11 across that reuse boundary. C04 remains C20 sound
     * data and must still dispatch at its source location. */
    DM1_V1_F0407_ClearRemovedChampionActionReceiptsPc34Compat(
        &state.world, 0);
    state.world.party.champions[0] = reRecruitedChampion;
    state.world.party.champions[0].present = 1;
    state.world.party.championCount = 1;
    state.world.party.activeChampionIndex = 0;
    memset(&dispatchResult, 0, sizeof(dispatchResult));
    assert(F0724_TIMELINE_Tick_Compat(&state.world.timeline,
               historicC11FireAtTick + 1u - state.world.timeline.nowTick));
    state.world.gameTick = historicC11FireAtTick + 1u;
    assert(F0887_ORCH_DispatchTimelineEvents_Compat(
               &state.world, &dispatchResult) == 3);
    assert(dispatchResult.emissionCount == 2);
    for (i = 0; i < dispatchResult.emissionCount; ++i) {
        const struct TickEmission_Compat *emission =
            &dispatchResult.emissions[i];
        if (emission->kind == EMIT_SOUND_REQUEST &&
            emission->payload[0] == DM1_SND_WOODEN_THUD &&
            emission->payload[1] == 1 && emission->payload[2] == 1 &&
            emission->payload[3] == 0) {
            sawSoundAfterStaleC11 = 1;
        }
        assert(emission->kind != EMIT_ACTION_ENABLED);
    }
    assert(sawSoundAfterStaleC11 == 1);
    assert(state.world.timeline.count == 0);
    assert(state.world.projectiles.count == 2);
    assert(state.world.projectiles.entries[0].slotIndex == 0);
    assert(state.world.projectiles.entries[0].ownerKind ==
           PROJECTILE_OWNER_CHAMPION);
    assert(state.world.projectiles.entries[0].ownerIndex == 0);
    assert(state.world.projectiles.entries[0].launchedAtTick ==
           (int)historicC11FireAtTick - 3);
    assert(state.world.projectiles.entries[0].scheduledAtTick ==
           (int)historicC11FireAtTick);
    assert(state.world.projectiles.entries[1].slotIndex == 1);
    assert(state.world.projectiles.entries[1].ownerKind ==
           PROJECTILE_OWNER_CHAMPION);
    assert(state.world.projectiles.entries[1].ownerIndex == 0);
    assert(state.world.projectiles.entries[1].launchedAtTick ==
           (int)historicC11FireAtTick - 1);
    assert(state.world.projectiles.entries[1].scheduledAtTick ==
           (int)historicC11FireAtTick + 2);
    assert((squareData[(1 * 3) + 2] & 0x07) == 5);
    assert(F0643_PARTY_ClearChampionSlot_Compat(&state.world.party, 0) == 1);
    assert(DM1_V1_F0330_ScheduleEnableChampionActionPc34Compat(
               &state.world, 0, 6) == 0);
    assert(DM1_V1_F0407_MarkPendingThrowActionHandPc34Compat(
               &state.world, 0) == 0);

    /* MENU.C F0407:1256-1259 and CHAMPION.C F0330:2233-2251 retain the
     * Champion[] index, not the party cell.  A projectile owned by champion
     * zero may remain live while zero and one exchange physical party slots;
     * the later C11 must still enable champion zero. */
    state.world.party.championCount = 2;
    state.world.party.champions[0].present = 1;
    state.world.party.champions[0].hp.current = 100;
    state.world.party.champions[0].cell = 0;
    state.world.party.champions[1] = state.world.party.champions[0];
    state.world.party.champions[1].cell = 1;
    memset(&state.world.projectiles, 0, sizeof(state.world.projectiles));
    state.world.projectiles.count = 1;
    state.world.projectiles.entries[0].slotIndex = 0;
    state.world.projectiles.entries[0].reserved3 = 1;
    state.world.projectiles.entries[0].ownerKind = PROJECTILE_OWNER_CHAMPION;
    state.world.projectiles.entries[0].ownerIndex = 0;
    state.world.projectiles.entries[0].launchedAtTick =
        (int)state.world.gameTick;
    state.world.projectiles.entries[0].scheduledAtTick =
        (int)state.world.gameTick + 1;
    assert(DM1_V1_F0330_ScheduleEnableChampionActionPc34Compat(
               &state.world, 0, 1) == 1);
    /* Positive timer control uses the first genuinely published C20,
     * retaining exact source index/carrier/priority independently of cells. */
    movedOwnerC04 = genuineC20;
    movedOwnerC04.fireAtTick = state.world.gameTick + 1u;
    assert(F0721_TIMELINE_Schedule_Compat(
               &state.world.timeline, &movedOwnerC04) == 1);
    state.world.party.champions[0].cell = 1;
    state.world.party.champions[1].cell = 0;
    assert(F0724_TIMELINE_Tick_Compat(&state.world.timeline, 1u));
    state.world.gameTick++;
    memset(&dispatchResult, 0, sizeof(dispatchResult));
    assert(F0887_ORCH_DispatchTimelineEvents_Compat(
               &state.world, &dispatchResult) == 2);
    assert(dispatchResult.emissionCount == 2);
    for (i = 0; i < dispatchResult.emissionCount; ++i) {
        const struct TickEmission_Compat *emission =
            &dispatchResult.emissions[i];
        if (emission->kind == EMIT_ACTION_ENABLED &&
            emission->payload[0] == 0) {
            sawActionEnabledAfterPartyCellMove = 1;
        }
        if (emission->kind == EMIT_SOUND_REQUEST &&
            emission->payload[0] == DM1_SND_WOODEN_THUD &&
            emission->payload[1] == 1 && emission->payload[2] == 1 &&
            emission->payload[3] == 0) {
            sawSoundAfterPartyCellMove = 1;
        }
    }
    assert(sawActionEnabledAfterPartyCellMove == 1);
    assert(sawSoundAfterPartyCellMove == 1);
    assert(state.world.party.champions[0].cell == 1);
    assert(state.world.party.champions[1].cell == 0);
    assert(state.world.projectiles.entries[0].ownerIndex == 0);
    assert(state.world.timeline.count == 0);
    M11_GameView_Shutdown(&state);
    return 0;
}
