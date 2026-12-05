/* OPEN-input public boundary: F0380(T), GAMELOOP.C:69 F0261(T),
 * :117 F0320, :124 GameTime++ expose the next F0380 input phase.
 * These tests exercise the real M10 owner, not a rescheduled deadline or
 * a fakewall-specific command shortcut. Synthetic source-shaped dungeon. */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "memory_door_action_pc34_compat.h"
#include "dm1_v1_sensor_trigger_pc34_compat.h"
#include "m11_game_view.h"
#include "dm1_v1_action_xp_graphic560_pc34_compat.h"
#include "dm1_v1_spell_casting_pc34_compat.h"
#include "dm1_v1_skill_experience_pc34_compat.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "dm1_v1_resurrection_pc34_compat.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>

static struct GameWorld_Compat world;
static struct DungeonDatState_Compat dungeon;
static struct DungeonMapDesc_Compat map;
static struct DungeonMapTiles_Compat tiles;
static struct DungeonThings_Compat things;
static unsigned char squares[9];
static unsigned short firstThings[9];
static M11_GameViewState view;

static void reset(void)
{
    int i;
    memset(&world, 0, sizeof(world));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(&map, 0, sizeof(map));
    memset(&tiles, 0, sizeof(tiles));
    memset(&things, 0, sizeof(things));
    for (i = 0; i < 9; ++i) {
        squares[i] = DUNGEON_ELEMENT_CORRIDOR << 5;
        firstThings[i] = THING_ENDOFLIST;
    }
    squares[3] = (DUNGEON_ELEMENT_FAKEWALL << 5) | 4;
    map.width = map.height = 3;
    tiles.squareData = squares;
    tiles.squareCount = 9;
    dungeon.maps = &map;
    dungeon.tiles = &tiles;
    dungeon.header.mapCount = 1;
    dungeon.loaded = dungeon.tilesLoaded = 1;
    things.squareFirstThings = firstThings;
    things.squareFirstThingCount = 9;
    things.loaded = 1;
    world.dungeon = &dungeon;
    world.things = &things;
    world.newPartyMapIndex = -1;
    world.gameTick = 100;
    world.party.mapX = world.party.mapY = 1;
    world.party.championCount = 1;
    world.party.activeChampionIndex = 0;
    world.party.champions[0].present = 1;
    world.party.champions[0].hp.current = 40;
    world.party.champions[0].hp.maximum = 40;
    world.party.champions[0].stamina.current = 100;
    world.party.champions[0].stamina.maximum = 100;
    for (i = 0; i < CHAMPION_SLOT_COUNT; ++i)
        world.party.champions[0].inventory[i] = THING_NONE;
}

static void clear_at(uint32_t time)
{
    struct TimelineEvent_Compat ev;
    memset(&ev, 0, sizeof(ev));
    ev.kind = TIMELINE_EVENT_SQUARE_STATE;
    ev.fireAtTick = time;
    ev.mapX = 1;
    ev.mapY = 0;
    ev.aux0 = DM1_EVENT_FAKEWALL;
    ev.aux1 = DOOR_EFFECT_CLEAR;
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline, &ev));
}

static int advance(unsigned char command, struct TickResult_Compat* result)
{
    struct TickInput_Compat input;
    memset(&input, 0, sizeof(input));
    input.tick = world.gameTick;
    input.command = command;
    return F0884_ORCH_AdvanceOneTick_Compat(&world, &input, result);
}

static void seed_view(void)
{
    M11_GameView_Init(&view);
    view.active = 1;
    view.sourceKind = M11_GAME_SOURCE_DIRECT_DUNGEON;
    strcpy(view.sourceId, "dm1");
    view.world = world;
    view.world.ownsDungeon = 0;
    view.world.party.champions[0].maxLoad = 100;
    view.world.party.champions[0].food = 1500;
    view.world.party.champions[0].water = 1500;
}

static void assert_fresh_view_hash(void)
{
    uint32_t fresh = 0;
    assert(F0891_ORCH_WorldHash_Compat(&view.world, &fresh));
    assert(view.lastWorldHash == fresh);
    assert(view.lastTickResult.worldHashPost == fresh);
}

static void put_word(unsigned char* bytes, unsigned int value)
{
    bytes[0] = (unsigned char)value;
    bytes[1] = (unsigned char)(value >> 8);
}

static void partial_death_preclock_drop(void)
{
    struct DungeonWeapon_Compat club;
    struct DungeonJunk_Compat bones;
    struct DungeonSensor_Compat sensor;
    unsigned char rawClub[4], rawBones[4], rawSensor[8];
    unsigned short heads[4] = {THING_TYPE_SENSOR << 10,
        THING_NONE, THING_NONE, THING_NONE};
    unsigned short columns[3] = {0, 0, 1};
    unsigned short clubThing = THING_TYPE_WEAPON << 10;
    int canonical;
    reset(); seed_view();
    memset(&club, 0, sizeof(club));
    memset(&bones, 0, sizeof(bones));
    memset(&sensor, 0, sizeof(sensor));
    memset(rawSensor, 0, sizeof(rawSensor));
    club.next = THING_ENDOFLIST; club.type = 23; /* DEFS.H C23_WEAPON_CLUB */
    bones.next = THING_NONE;
    put_word(rawClub, club.next); put_word(rawClub + 2, club.type);
    put_word(rawBones, THING_NONE); put_word(rawBones + 2, 0);
    things.weapons = &club; things.weaponCount = things.thingCounts[THING_TYPE_WEAPON] = 1;
    things.junks = &bones; things.junkCount = things.thingCounts[THING_TYPE_JUNK] = 1;
    things.sensors = &sensor; things.sensorCount = things.thingCounts[THING_TYPE_SENSOR] = 1;
    things.rawThingData[THING_TYPE_WEAPON] = rawClub;
    things.rawThingData[THING_TYPE_JUNK] = rawBones;
    things.rawThingData[THING_TYPE_SENSOR] = rawSensor;
    dungeon.header.thingCounts[THING_TYPE_WEAPON] = 1;
    dungeon.header.thingCounts[THING_TYPE_JUNK] = 1;
    dungeon.header.thingCounts[THING_TYPE_SENSOR] = 1;
    canonical = dm1_v1_dungeon_get_object_type_pc34(&things, clubThing);
    assert(canonical >= 0 && canonical < 512);
    sensor.next = THING_ENDOFLIST;
    sensor.sensorType = DM1_SENSOR_FLOOR_OBJECT;
    sensor.sensorData = canonical;
    sensor.value = 2; sensor.effect = DM1_EFFECT_SET;
    sensor.targetMapX = 1; sensor.targetMapY = 0;
    put_word(rawSensor, sensor.next);
    put_word(rawSensor + 2, sensor.sensorType | ((unsigned int)canonical << 7));
    put_word(rawSensor + 4, 2u << 7);
    put_word(rawSensor + 6, 1u << 6);
    squares[4] |= DUNGEON_SQUARE_MASK_THING_LIST;
    dungeon.columnsCumulativeSquareFirstThingCount = columns;
    dungeon.dungeonColumnCount = 3;
    things.squareFirstThings = heads; things.squareFirstThingCount = 4;
    view.world.party.championCount = 2;
    view.world.party.champions[0].cell = 0;
    view.world.party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT] = clubThing;
    view.world.party.champions[1] = view.world.party.champions[0];
    view.world.party.champions[1].cell = 1;
    view.world.party.champions[1].inventory[CHAMPION_SLOT_HAND_LEFT] = THING_NONE;
    view.world.pendingChampionCombat[0].damageApplied = 40;
    (void)M11_GameView_AdvanceIdleTick(&view);
    assert(view.world.gameTick == 101 && !view.partyDead && !view.world.partyDead);
    assert(view.world.party.champions[0].hp.current == 0);
    assert(view.world.party.champions[1].hp.current == 40);
    assert(view.world.party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT] == THING_NONE);
    assert(view.championDeathHandledMask & 1u);
    assert(bones.type == DM1_JUNK_TYPE_BONES && bones.doNotDiscard && bones.chargeCount == 0);
    assert((unsigned short)(rawBones[0] | ((unsigned int)rawBones[1] << 8)) == bones.next);
    assert(bones.next != THING_NONE); /* F0166 allocated, then physically linked */
    assert(view.world.timeline.count == 1);
    assert(view.world.timeline.events[0].kind == TIMELINE_EVENT_SQUARE_STATE);
    assert(view.world.timeline.events[0].aux0 == DM1_EVENT_FAKEWALL);
    assert(view.world.timeline.events[0].fireAtTick == 102); /* T100 + Value2 */
    {
        unsigned short ref = heads[0];
        int clubOwners = 0, bonesOwners = 0, guard = 0;
        while (ref != THING_NONE && ref != THING_ENDOFLIST && guard++ < 4) {
            int type = THING_GET_TYPE(ref);
            assert(THING_GET_INDEX(ref) == 0);
            if (type == THING_TYPE_SENSOR) ref = sensor.next;
            else if (type == THING_TYPE_WEAPON) { ++clubOwners; ref = club.next; }
            else { assert(type == THING_TYPE_JUNK); ++bonesOwners; ref = bones.next; }
        }
        assert(ref == THING_ENDOFLIST && clubOwners == 1 && bonesOwners == 1);
        assert((unsigned short)(rawClub[0] | ((unsigned int)rawClub[1] << 8)) == club.next);
        assert((unsigned short)(rawBones[0] | ((unsigned int)rawBones[1] << 8)) == bones.next);
    }
    M11_Audio_Shutdown(&view.audioState);
}

static void public_m11_boundaries(void)
{
    reset(); clear_at(101); seed_view();
    (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP);
    assert(view.world.party.mapY == 0 && view.world.gameTick == 101);
    assert(view.world.timeline.count == 1);
    assert(view.world.timeline.events[0].fireAtTick == 101);
    assert((squares[3] & 4) != 0); /* future C07 was NOT dispatched */
    M11_Audio_Shutdown(&view.audioState);

    reset(); clear_at(100); seed_view();
    (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP);
    assert(view.world.party.mapY == 0 && view.world.gameTick == 101);
    assert(view.world.timeline.count == 1);
    assert(view.world.timeline.events[0].fireAtTick == 101);
    assert((squares[3] & 4) != 0); /* occupied due-now C07 retries */
    M11_Audio_Shutdown(&view.audioState);

    reset(); squares[3] &= (unsigned char)~4u; seed_view();
    (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP);
    assert(view.world.gameTick == 100 && view.world.party.mapY == 1);
    assert(view.dm1V1MovementPipeline.disabledMovementTicks == 0);
    M11_Audio_Shutdown(&view.audioState);

    reset(); seed_view();
    view.dm1V1MovementPipeline.disabledMovementTicks = 2;
    view.world.disabledMovementTicks = 2;
    (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP);
    assert(view.world.gameTick == 100 && view.world.party.mapY == 1);
    assert(view.dm1V1MovementPipeline.disabledMovementTicks == 2);
    assert(view.world.disabledMovementTicks == 2);
    assert(view.dm1V1MovementPipeline.commandQueue.count == 1);
    (void)M11_GameView_AdvanceIdleTick(&view);
    assert(view.world.gameTick == 101 && view.world.party.mapY == 1);
    assert(view.dm1V1MovementPipeline.disabledMovementTicks == 1);
    assert(view.world.disabledMovementTicks == 1);
    (void)M11_GameView_AdvanceIdleTick(&view);
    assert(view.world.gameTick == 102 && view.world.party.mapY == 1);
    assert(view.dm1V1MovementPipeline.disabledMovementTicks == 0);
    (void)M11_GameView_AdvanceIdleTick(&view);
    assert(view.world.gameTick == 103 && view.world.party.mapY == 0);
    M11_Audio_Shutdown(&view.audioState);

    reset(); squares[3] = 0; seed_view();
    (void)M11_GameView_HandlePointerButton(&view, 112, 80, 2);
    assert(view.world.gameTick == 100 && view.world.timeline.count == 0);
    assert(M11_GameView_ShowDialogOverlay(&view, "BLOCKING"));
    (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP);
    assert(view.world.gameTick == 100 && view.world.party.mapY == 1);
    assert(view.dm1V1MovementPipeline.commandQueue.count == 0);
    M11_Audio_Shutdown(&view.audioState);

    /* A real F0407 SHOOT command with both source hands empty cannot
     * launch ammunition. F0391 returns FALSE, leaving input time open. */
    reset(); seed_view();
    assert(!M11_GameView_TriggerNonMeleeActionByIndex(&view, 0, DM1_ACTION_SHOOT));
    assert(view.world.gameTick == 100 && view.world.projectiles.count == 0);
    assert_fresh_view_hash();
    {
        int sawFailure = 0;
        for (int i = 0; i < M11_MESSAGE_LOG_CAPACITY; ++i)
            if (strstr(view.messageLog.entries[i].text, "NO AMMUNITION"))
                sawFailure = 1;
        assert(sawFailure); /* actual F0407 branch, not admission rejection */
    }
    M11_Audio_Shutdown(&view.audioState);

    /* MENU.C:1824-1841: a valid, paid Lo Ful Ir fails its FIRST missing
     * skill practice check. Seed 9 is the established synthetic practice
     * fixture in test_m11_action_stamina_runtime_pc34_compat.c; this never
     * changes or filters the original-media campaign RNG. */
    reset(); seed_view();
    view.world.party.champions[0].mana.current = 100;
    view.world.party.champions[0].mana.maximum = 100;
    view.world.lifecycle.lastCreatureAttackTime = view.world.gameTick;
    assert(F0730_COMBAT_RngInit_Compat(&view.world.masterRng, 9u));
    assert(M11_GameView_OpenSpellPanel(&view));
    assert(M11_GameView_EnterRune(&view, DM1_POWER_LO));
    assert(M11_GameView_EnterRune(&view, DM1_ELEM_FUL));
    assert(M11_GameView_EnterRune(&view, DM1_CLASS_IR));
    {
        struct RngState_Compat oracle = view.world.masterRng;
        int level = M11_GameView_GetSkillLevel(&view, 0, DM1_SKILL_IDX_FIRE);
        int missing = 3 + (DM1_POWER_LO + 1) - level;
        int fireBefore = view.world.lifecycle.champions[0]
            .skills20[DM1_SKILL_IDX_FIRE].experience;
        int wizardBefore = view.world.lifecycle.champions[0]
            .skills20[DM1_SKILL_IDX_WIZARD].experience;
        int rng8 = F0732_COMBAT_RngRandom_Compat(&oracle, 8);
        int experience;
        assert(missing > 0);
        assert(F0732_COMBAT_RngRandom_Compat(&oracle, 128) > 15);
        experience = ((int)dm1_spell_experience(1, 3, rng8) >> missing) * 2;
        assert(view.world.party.champions[0].mana.current == 87);
        (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_SPELL_CAST);
        assert(view.world.gameTick == 100 && view.world.projectiles.count == 0);
        assert(view.world.masterRng.seed == oracle.seed);
        assert(view.world.party.champions[0].mana.current == 87);
        assert(view.spellBuffer.runeCount == 0);
        assert(strstr(view.inspectDetail, "NEEDS MORE PRACTICE") != NULL);
        assert(view.world.lifecycle.champions[0]
            .skills20[DM1_SKILL_IDX_FIRE].experience == fireBefore + experience);
        assert(view.world.lifecycle.champions[0]
            .skills20[DM1_SKILL_IDX_WIZARD].experience == wizardBefore + experience);
        assert_fresh_view_hash();
    }
    M11_Audio_Shutdown(&view.audioState);

    /* F0399 pays a genuine rune. F0410 rejects a lone power symbol;
     * F0408 returns FALSE without refund or StopWaiting. This is the
     * existing public spell-pointer fixture's paid failure boundary. */
    reset(); seed_view();
    view.world.party.champions[0].mana.current = 100;
    view.world.party.champions[0].mana.maximum = 100;
    (void)M11_GameView_HandlePointerButton(&view, 234, 43, 2);
    assert(view.spellPanelOpen && view.dm1SpellCasting.magicCasterIndex == 0);
    assert(M11_GameView_EnterRune(&view, 0));
    {
        int paidMana = view.world.party.champions[0].mana.current;
        assert(paidMana < 100);
        (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_SPELL_CAST);
        assert(view.world.gameTick == 100);
        assert(view.world.party.champions[0].mana.current == paidMana);
        assert(view.spellBuffer.runeCount == 0);
        assert(strstr(view.lastOutcome, "MEANINGLESS SPELL") != NULL);
    }
    M11_Audio_Shutdown(&view.audioState);
}

static void public_keyboard_item_phase(void)
{
    struct DungeonWeapon_Compat club;
    unsigned char rawClub[4];
    unsigned short heads[3] = {THING_NONE, THING_NONE, THING_NONE};
    unsigned short columns[3] = {0, 0, 0};
    unsigned short item = THING_TYPE_WEAPON << 10;
    reset(); seed_view();
    memset(&club, 0, sizeof(club));
    club.next = THING_ENDOFLIST; club.type = 23;
    put_word(rawClub, club.next); put_word(rawClub + 2, club.type);
    things.weapons = &club;
    things.weaponCount = things.thingCounts[THING_TYPE_WEAPON] = 1;
    things.rawThingData[THING_TYPE_WEAPON] = rawClub;
    dungeon.header.thingCounts[THING_TYPE_WEAPON] = 1;
    dungeon.columnsCumulativeSquareFirstThingCount = columns;
    dungeon.dungeonColumnCount = 3;
    things.squareFirstThings = heads; things.squareFirstThingCount = 3;
    view.world.party.champions[0].inventory[CHAMPION_SLOT_HAND_RIGHT] = item;
    (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_DROP_ITEM);
    assert(view.world.gameTick == 101);
    assert(view.world.party.champions[0].inventory[CHAMPION_SLOT_HAND_RIGHT] == THING_NONE);
    assert((heads[0] & 0x3fffu) == item && club.next == THING_ENDOFLIST);
    assert((rawClub[0] | ((unsigned int)rawClub[1] << 8)) == club.next);
    assert_fresh_view_hash();
    (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_PICKUP_ITEM);
    assert(view.world.gameTick == 102 && view.leaderHandObjectPresent);
    assert((view.leaderHandThing & 0x3fffu) == item);
    assert(!(squares[4] & DUNGEON_SQUARE_MASK_THING_LIST));
    assert_fresh_view_hash();
    (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_DROP_ITEM);
    assert(view.world.gameTick == 103 && !view.leaderHandObjectPresent);
    assert((heads[0] & 0x3fffu) == item && club.next == THING_ENDOFLIST);
    assert((rawClub[0] | ((unsigned int)rawClub[1] << 8)) == club.next);
    assert_fresh_view_hash();
    (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_DROP_ITEM);
    assert(view.world.gameTick == 103); /* nothing to drop: no F0374 */
    M11_Audio_Shutdown(&view.audioState);
}

int main(void)
{
    struct TickResult_Compat result;
    reset();
    clear_at(100);
    assert(advance(CMD_MOVE_NORTH, &result) == ORCH_OK);
    assert(world.gameTick == 101 && world.party.mapY == 0);
    assert((squares[3] & 4) != 0 && world.timeline.count == 1);
    assert(world.timeline.events[0].fireAtTick == 101);

    reset();
    clear_at(101);
    assert(advance(CMD_MOVE_NORTH, &result) == ORCH_OK);
    assert(world.gameTick == 101 && world.party.mapY == 0);
    assert((squares[3] & 4) != 0 && world.timeline.count == 1);
    assert(advance(CMD_NONE, &result) == ORCH_OK);
    assert(world.gameTick == 102 && world.timeline.count == 1);
    assert(world.timeline.events[0].fireAtTick == 102);
    assert((squares[3] & 4) != 0); /* F0242 occupied-square retry */

    reset();
    clear_at(100); /* queued zero-delay at the current open input time */
    assert(advance(CMD_NONE, &result) == ORCH_OK);
    assert(world.gameTick == 101 && world.party.mapY == 1);
    assert((squares[3] & 4) == 0 && world.timeline.count == 0);

    /* RED must first expose M11's real future-deadline phase violation,
     * rather than aborting on the independent old M10 death-clock bug. */
    public_m11_boundaries();
    public_keyboard_item_phase();
    partial_death_preclock_drop();
    reset();
    world.pendingChampionCombat[0].damageApplied = 40;
    assert(advance(CMD_MOVE_NORTH, &result) == ORCH_PARTY_DEAD);
    assert(world.gameTick == 100 && world.party.mapY == 0);
    assert(world.party.champions[0].hp.current == 0);
    assert(advance(CMD_MOVE_EAST, &result) == ORCH_PARTY_DEAD);
    assert(world.gameTick == 100 && world.party.mapX == 1 && world.party.mapY == 0);
    puts("PASS source frame timeline/clock/command boundaries");
    return 0;
}
