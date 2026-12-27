/* Genuine public M11 spell/leader-hand-throw callers on declared source
 * pools. F0412/F0328 payments precede F0212; NO_BIRTH must consume the
 * original hand exactly once. No original-media or physical SDL claim. */
#define DM1_M11_PAID_PROJECTILE_TEST_ENTRY f0165_retained_paid_controls_main
#include "test_m11_dm1_paid_projectile_pc34_compat.c"
#undef DM1_M11_PAID_PROJECTILE_TEST_ENTRY
#include "dm1_v1_throw_shoot_pc34_compat.h"

static struct DungeonWeapon_Compat callerWeapon;
static unsigned char callerRawWeapon[4];

static void caller_weapon(void)
{
    memset(&callerWeapon, 0, sizeof(callerWeapon));
    memset(callerRawWeapon, 0, sizeof(callerRawWeapon));
    callerWeapon.next = THING_ENDOFLIST;
    callerRawWeapon[0] = 0xfe; callerRawWeapon[1] = 0xff;
    f.things.weapons = &callerWeapon; f.things.weaponCount = 1;
    f.things.thingCounts[5] = f.dungeon.header.thingCounts[5] = 1;
    f.things.rawThingData[5] = callerRawWeapon;
}

/* Declared cold ownership, before public command admission. F0298/F0300
 * subtract real F0140 immediately; a zero-load fixture would underflow. */
static int caller_cold_load(M11_GameViewState* view)
{
    int total = 0, weight;
    for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot) {
        unsigned short thing = view->world.party.champions[0].inventory[slot];
        if (thing == THING_NONE) continue;
        if (!dm1_v1_dungeon_get_object_weight_f0140_pc34(view->world.things, thing, &weight)) return 0;
        total += weight;
    }
    if (view->leaderHandObjectPresent) {
        if (!dm1_v1_dungeon_get_object_weight_f0140_pc34(view->world.things, view->leaderHandThing, &weight)) return 0;
        total += weight;
    }
    view->world.party.champions[0].load = (unsigned short)total;
    return 1;
}

static int caller_floor_owner(const M11_GameViewState* view, unsigned short identity)
{
    const struct DungeonDatState_Compat* d = view->world.dungeon;
    const struct DungeonThings_Compat* t = view->world.things;
    int count = 0;
    for (int map = 0; map < d->header.mapCount; ++map)
        for (int x = 0; x < d->maps[map].width; ++x)
            for (int y = 0; y < d->maps[map].height; ++y) {
                if (!(d->tiles[map].squareData[x * d->maps[map].height + y] & DUNGEON_SQUARE_MASK_THING_LIST)) continue;
                int head = F0510_DUNGEON_GetSquareFirstThingIndex_Compat(d, map, x, y), guard = 0;
                if (head < 0 || head >= t->squareFirstThingCount) return -1;
                unsigned short thing = t->squareFirstThings[head];
                while (thing != THING_ENDOFLIST) {
                    if (thing == THING_NONE || ++guard > 128) return -1;
                    if ((thing & 0x3fffu) == identity) ++count;
                    thing = F0512_DUNGEON_GetThingNext_Compat(t, thing);
                }
            }
    return count;
}

static int actual_paid_cast_full_pool(void)
{
    static M11_GameViewState view;
    int slot = -1;
    CHECK(!paid_fixture(1, 128, 1));
    /* Real compressed SFT used prefix + spare NONE capacity; no artificial
     * empty floor head is needed to make the future party birth fit. */
    f.things.squareFirstThingCount = f.dungeon.header.squareFirstThingCount = 4;
    f.squares[1] &= (unsigned char)~DUNGEON_SQUARE_MASK_THING_LIST;
    for (int i = 0; i < 4; ++i) f.sft[i] = THING_NONE;
    memset(fullColumns, 0, sizeof(fullColumns));
    for (int i = 0; i < SOURCE_C14_POOL_SIZE; ++i) {
        struct ProjectileCreateInput_Compat input;
        make_launch(&input, 1, 1);
        CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world, &input, &slot) && slot == i);
    }
    adopt_view(&view);
    CHECK(paid_runes(&view, 1));
    CHECK(M11_GameView_CastSpell(&view));
    CHECK(view.world.gameTick == 101 && !view.world.pc34NativeTimelineFault &&
        view.world.party.champions[0].mana.current == 200 - paid_mana_cost(1));
    CHECK(view.world.projectiles.count == SOURCE_C14_POOL_SIZE &&
        fullRows[0].slot == 0xff80 && fullRows[0].kineticEnergy == 72 && fullRows[0].attack == 90 &&
        view.world.projectiles.entries[0].mapIndex == 0 && view.world.projectiles.entries[0].mapY == 1 &&
        view.world.pc34F0165DiscardState.last_discarded_map[14] == 1 && c11_owner_count(&view.world, 142) == 1);
    for (int i = 0; i < SOURCE_C14_POOL_SIZE; ++i)
        CHECK(F0890g_ORCH_ValidateF0218ImpactOwner_Compat(&view.world, i));
    M11_GameView_Shutdown(&view);
    return 0;
}

static int actual_paid_cast_late_c11_failure(void)
{
    static M11_GameViewState view;
    static struct DungeonSensor_Compat sensor;
    static unsigned char rawSensor[8];
    static struct DungeonTeleporter_Compat tp;
    static unsigned char rawTp[6];
    struct DM1_Event_V1 source; struct TimelineEvent_Compat payload;
    int slot = -1;
    CHECK(!paid_fixture(1, SOURCE_C14_POOL_SIZE + 1, 1));
    caller_weapon();
    f.things.squareFirstThingCount = f.dungeon.header.squareFirstThingCount = 4;
    f.squares[1] &= (unsigned char)~DUNGEON_SQUARE_MASK_THING_LIST;
    for (int i = 0; i < 4; ++i) f.sft[i] = THING_NONE;
    memset(fullColumns, 0, sizeof(fullColumns));
    memset(&sensor, 0, sizeof(sensor)); memset(rawSensor, 0, sizeof(rawSensor));
    sensor.next = THING_ENDOFLIST; sensor.sensorType = 1;
    rawSensor[0] = 0xfe; rawSensor[1] = 0xff; rawSensor[2] = 1;
    f.things.sensors = &sensor; f.things.rawThingData[3] = rawSensor;
    f.things.sensorCount = f.things.thingCounts[3] = f.dungeon.header.thingCounts[3] = 1;
    sensor.targetMapX = sensor.targetMapY = 1; sensor.localMultiple = 0x84;
    rawSensor[6] = 0x40; rawSensor[7] = 0x08;
    memset(&tp, 0, sizeof(tp)); memset(rawTp, 0, sizeof(rawTp));
    tp.next = THING_ENDOFLIST; tp.scope = 3; tp.targetMapY = tp.targetMapIndex = 1;
    rawTp[0] = 0xfe; rawTp[1] = 0xff; rawTp[2] = 0x20; rawTp[3] = 0x60; rawTp[5] = 1;
    f.things.teleporters = &tp; f.things.rawThingData[1] = rawTp;
    f.things.teleporterCount = f.things.thingCounts[1] = f.dungeon.header.thingCounts[1] = 1;
    secondSquares[0] = (DUNGEON_ELEMENT_TELEPORTER << 5) | 0x08;
    CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon, &f.things, 0x0400, THING_ENDOFLIST, 1, 0, 0));
    CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon, &f.things, 0x0c00, THING_ENDOFLIST, 1, 0, 1));
    f.dungeon.dm1SensorEditionPolicyBound = f.dungeon.dm1SensorF0268PriorityByEffect = 1;
    for (int i = 0; i < SOURCE_C14_POOL_SIZE; ++i) {
        struct ProjectileCreateInput_Compat input;
        make_launch(&input, 1, 1);
        if (!i) { input.category = PROJECTILE_CATEGORY_KINETIC;
            input.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW; input.associatedThing = 0x1400; }
        CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world, &input, &slot) && slot == i);
    }
    adopt_view(&view);
    CHECK(paid_runes(&view, 1));
    CHECK(!M11_GameView_CastSpell(&view));
    /* The necessary precondition admitted the unchanged present C11
     * footprint. Real Slot drop won physical0, C48 then won physical60;
     * only the later source F0330/C11 runs out. This is not NONE/rollback. */
    CHECK(view.world.pc34NativeTimelineFault == 1 && view.world.gameTick == 100 &&
        view.world.timeline.count == SOURCE_C14_POOL_SIZE + 1 &&
        view.world.projectiles.count == SOURCE_C14_POOL_SIZE &&
        view.world.party.champions[0].mana.current == 200 - paid_mana_cost(1) &&
        view.world.lifecycle.champions[0].skills20[DM1_SKILL_FIRE].experience > 128000 &&
        view.world.projectileDisabledMovementTicks == 4 && c11_owner_count(&view.world, 142) == 0);
    CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&view.world.timeline, 0, &source, &payload) &&
        source.type == DM1_EVENT_CORRIDOR && source.priority == 1 && source.map_time == DM1_MAP_TIME_MAKE(1, 100));
    CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&view.world.timeline, SOURCE_C14_POOL_SIZE, &source, &payload) &&
        source.type == DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS && source.map_time == DM1_MAP_TIME_MAKE(0, 101) &&
        payload.aux0 == 0 && fullRows[0].eventIndex == SOURCE_C14_POOL_SIZE && fullRows[0].slot == 0xff80);
    CHECK(caller_floor_owner(&view, 0x1400) == 1 && !view.leaderHandObjectPresent &&
        view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] == THING_NONE &&
        view.world.pc34F0165DiscardState.last_discarded_map[14] == 1);
    M11_GameView_Shutdown(&view);
    return 0;
}

struct ThrowPayment {
    uint32_t rng;
    int stamina, disabled;
    unsigned long experience;
};

static int actual_public_throw(int fullPool, struct ThrowPayment* payment)
{
    static M11_GameViewState view;
    int slot = -1;
    CHECK(!paid_fixture(1, 128, 0));
    caller_weapon();
    f.squares[0] = DUNGEON_ELEMENT_CORRIDOR << 5; /* real open front square */
    if (fullPool) for (int i = 0; i < 3; ++i) {
        struct ProjectileCreateInput_Compat input;
        make_launch(&input, 1, 0); input.mapY = 1;
        CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world, &input, &slot) && slot == i);
    }
    adopt_view(&view);
    CHECK(DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(&view, 0x1400));
    CHECK(caller_cold_load(&view));
    CHECK(M11_GameView_HandlePointer(&view, 100, 50, 1) != M11_GAME_INPUT_IGNORED);
    CHECK(!view.world.pc34NativeTimelineFault && !view.leaderHandObjectPresent &&
        view.leaderHandThing == THING_NONE &&
        view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] == THING_NONE);
    CHECK(view.world.projectiles.count == (fullPool ? 3 : 1) &&
        caller_floor_owner(&view, 0x1400) == (fullPool ? 1 : 0));
    for (int i = 0; i < view.world.projectiles.count; ++i)
        CHECK(F0890g_ORCH_ValidateF0218ImpactOwner_Compat(&view.world, i));
    payment->rng = view.world.masterRng.seed;
    payment->stamina = view.world.party.champions[0].stamina.current;
    payment->disabled = view.world.projectileDisabledMovementTicks;
    payment->experience = view.world.lifecycle.champions[0].skills20[LIFECYCLE_SKILL_THROW].experience;
    /* BASE.C F0027, cold seed1, F0328's declared RANDOM16/16/32 prefix;
     * the public command's one GAMELOOP phase ages G0311 from4 to3. */
    CHECK(payment->rng == UINT32_C(0xff5f14f2) && payment->stamina < 500 &&
        payment->disabled == 3 && payment->experience > 128000);
    CHECK(view.dm1V1MovementPipeline.projectileDisabledMovementTicks == 3 &&
        view.dm1V1MovementPipeline.lastProjectileDisabledMovementDirection == view.world.party.direction);
    M11_GameView_Shutdown(&view);
    return 0;
}

static int actual_action_hand_throw_fallback(void)
{
    static M11_GameViewState view;
    int slot = -1, foundC11 = 0;
    CHECK(!paid_fixture(1, 128, 0));
    caller_weapon();
    for (int i = 0; i < 3; ++i) {
        struct ProjectileCreateInput_Compat input;
        make_launch(&input, 1, 0); input.mapY = 1;
        CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world, &input, &slot) && slot == i);
    }
    f.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] = 0x1400;
    adopt_view(&view);
    CHECK(caller_cold_load(&view));
    CHECK(M11_GameView_TriggerNonMeleeActionByIndex(&view, 0, 42));
    CHECK(!view.world.pc34NativeTimelineFault && !view.leaderHandObjectPresent &&
        view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] == THING_NONE &&
        caller_floor_owner(&view, 0x1400) == 1 && view.world.projectiles.count == 3 &&
        view.world.party.champions[0].stamina.current < 500 &&
        view.world.projectileDisabledMovementTicks == 3 &&
        view.dm1V1MovementPipeline.projectileDisabledMovementTicks == 3 &&
        view.dm1V1MovementPipeline.lastProjectileDisabledMovementDirection == view.world.party.direction);
    for (int physical = 0; physical < view.world.timeline.capacity; ++physical) {
        struct DM1_Event_V1 source; struct TimelineEvent_Compat payload;
        if (!F0731_TIMELINE_NativeSlotLookup_Compat(&view.world.timeline, physical, &source, &payload) ||
            source.type != DM1_EVENT_ENABLE_CHAMPION_ACTION) continue;
        CHECK(source.b_mapX == 2 && payload.aux1 == 2);
        ++foundC11;
    }
    CHECK(foundC11 == 1);
    M11_GameView_Shutdown(&view);
    return 0;
}

struct PrefixSpy {
    M11_GameViewState* view;
    unsigned short savedAction;
    int count, bad;
};
static int prefix_sound(void* user, struct GameWorld_Compat* world,
    const DM1SourceSoundRequest_Compat* request)
{
    struct PrefixSpy* spy = user;
    if (!request || world != &spy->view->world) { spy->bad = 1; return 0; }
    if (request->soundIndex != 13) return 1;
    ++spy->count;
    /* Real callback is after F0298/temp restore, BEFORE stamina/C11/XP.
     * BASE.C seed2 first draw is exactly7681cc65; no three-draw prefetch. */
    if (world->masterRng.seed != UINT32_C(0x7681cc65) ||
        spy->view->leaderHandObjectPresent || spy->view->leaderHandThing != THING_NONE ||
        world->party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] != spy->savedAction ||
        world->party.champions[0].load != 5 ||
        world->party.champions[0].stamina.current != 500 ||
        world->lifecycle.champions[0].skills20[LIFECYCLE_SKILL_THROW].experience != 499 ||
        c11_owner_count(world, 1004) != 0) spy->bad = 1;
    return 1;
}
static int actual_leader_levelup_prefix(void)
{
    static M11_GameViewState view;
    static struct DungeonWeapon_Compat weapons[2];
    static unsigned char rawWeapons[8];
    struct PrefixSpy spy;
    CHECK(!paid_fixture(1, 128, 0));
    caller_weapon();
    memset(weapons, 0, sizeof(weapons)); memset(rawWeapons, 0, sizeof(rawWeapons));
    for (int i = 0; i < 2; ++i) {
        weapons[i].next = THING_ENDOFLIST; weapons[i].type = 8;
        rawWeapons[i*4] = 0xfe; rawWeapons[i*4+1] = 0xff; rawWeapons[i*4+2] = 8;
    }
    f.things.weapons = weapons; f.things.rawThingData[5] = rawWeapons;
    f.things.weaponCount = f.things.thingCounts[5] = f.dungeon.header.thingCounts[5] = 2;
    f.squares[0] = DUNGEON_ELEMENT_CORRIDOR << 5;
    f.world.party.champions[0].hp.current = f.world.party.champions[0].hp.maximum = 100;
    f.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 50;
    for (int i = 0; i < 4; ++i) f.world.party.champions[0].skillExperience[i] = 0;
    f.world.party.champions[0].skillExperience[LIFECYCLE_SKILL_NINJA] = 499;
    f.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] = 0x1401;
    CHECK(F0859_LIFECYCLE_Init_Compat(&f.world.lifecycle, &f.world.party));
    for (int i = 0; i < 20; ++i) {
        f.world.lifecycle.champions[0].skills20[i].experience = 0;
        f.world.lifecycle.champions[0].skills20[i].temporaryExperience = 0;
    }
    f.world.lifecycle.champions[0].skills20[LIFECYCLE_SKILL_NINJA].experience = 499;
    f.world.lifecycle.champions[0].skills20[LIFECYCLE_SKILL_THROW].experience = 499;
    /* No admitted owner may be erased by the cold timeline constructor.
     * Timeline's public/native clocks must be initialized together. */
    CHECK(f.world.timeline.count == 0 && f.world.timeline.nativePool.eventCount == 0 &&
        f.world.projectiles.count == 0);
    for (int i = 0; i < 3; ++i)
        CHECK(f.c14[i].next == THING_NONE && read_u16(f.rawC14[i]) == THING_NONE);
    f.world.gameTick = f.world.lifecycle.gameTime = 1000;
    CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline, 1000, 128));
    f.world.lifecycle.lastCreatureAttackTime = 1000;
    f.world.masterRng.seed = 2;
    adopt_view(&view);
    CHECK(DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(&view, 0x1400));
    CHECK(caller_cold_load(&view) && view.world.party.champions[0].load == 10);
    memset(&spy, 0, sizeof(spy)); spy.view = &view; spy.savedAction = 0x1401;
    view.dm1Pc34SourceSoundBound = 1;
    view.dm1Pc34SourceSoundRuntime.user = &spy;
    view.dm1Pc34SourceSoundRuntime.request = prefix_sound;
    view.dm1Pc34SourceSoundRuntime.flushPending = NULL;
    CHECK(M11_GameView_HandlePointer(&view, 100, 50, 1) != M11_GAME_INPUT_IGNORED);
    CHECK(spy.count == 1 && !spy.bad && !view.world.pc34NativeTimelineFault);
    /* literal-f0328-levelup.py: source-only independently frozen arithmetic. */
    CHECK(view.world.masterRng.seed == UINT32_C(0x688c334d) &&
        view.world.lifecycle.champions[0].skills20[LIFECYCLE_SKILL_THROW].experience == 531 &&
        view.world.lifecycle.champions[0].skills20[LIFECYCLE_SKILL_NINJA].experience == 531 &&
        view.world.party.champions[0].hp.maximum == 104 &&
        view.world.party.champions[0].stamina.maximum == 530 &&
        view.world.projectiles.count == 1 && f.c14[0].slot == 0x1400 &&
        f.c14[0].kineticEnergy == 92 && f.c14[0].attack == 40 &&
        view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] == 0x1401 &&
        !view.leaderHandObjectPresent && view.world.party.champions[0].load == 5);
    M11_GameView_Shutdown(&view);
    return 0;
}

struct ShootSpy { M11_GameViewState* view; int count, bad; };
static int shoot_sound(void* user, struct GameWorld_Compat* world,
    const DM1SourceSoundRequest_Compat* request)
{
    struct ShootSpy* spy = user;
    if (!request || world != &spy->view->world) { spy->bad = 1; return 0; }
    if (request->soundIndex != 13) return 1;
    ++spy->count;
    /* MENU.C:1392-1395 direction -> F0300 READY -> sound -> F0326. */
    if (world->party.champions[0].direction != world->party.direction ||
        world->party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT] != THING_NONE ||
        world->party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] != 0x1400 ||
        world->party.champions[0].load != 10 || world->projectiles.count != 0)
        spy->bad = 1;
    return 1;
}
static int actual_shoot_prefix(void)
{
    static M11_GameViewState view;
    static struct DungeonWeapon_Compat weapons[2];
    static unsigned char rawWeapons[8];
    struct ShootSpy spy;
    CHECK(!paid_fixture(1, 128, 0));
    memset(weapons, 0, sizeof(weapons)); memset(rawWeapons, 0, sizeof(rawWeapons));
    for (int i = 0; i < 2; ++i) {
        weapons[i].next = THING_ENDOFLIST; weapons[i].type = i ? 27 : 25;
        rawWeapons[i*4] = 0xfe; rawWeapons[i*4+1] = 0xff; rawWeapons[i*4+2] = i ? 27 : 25;
    }
    f.things.weapons = weapons; f.things.rawThingData[5] = rawWeapons;
    f.things.weaponCount = f.things.thingCounts[5] = f.dungeon.header.thingCounts[5] = 2;
    f.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] = 0x1400;
    f.world.party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT] = 0x1401;
    adopt_view(&view);
    CHECK(caller_cold_load(&view) && view.world.party.champions[0].load == 12);
    memset(&spy, 0, sizeof(spy)); spy.view = &view;
    view.dm1Pc34SourceSoundBound = 1; view.dm1Pc34SourceSoundRuntime.user = &spy;
    view.dm1Pc34SourceSoundRuntime.request = shoot_sound;
    view.dm1Pc34SourceSoundRuntime.flushPending = NULL;
    CHECK(M11_GameView_TriggerNonMeleeActionByIndex(&view, 0, 32));
    CHECK(spy.count == 1 && !spy.bad && !view.world.pc34NativeTimelineFault &&
        view.world.projectiles.count == 1 && f.c14[0].slot == 0x1401 &&
        f.c14[0].kineticEnergy == 60 && f.c14[0].attack == 120 &&
        view.world.projectileDisabledMovementTicks == 3 &&
        view.world.lastProjectileDisabledMovementDirection == view.world.party.direction &&
        view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] == 0x1400 &&
        view.world.party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT] == THING_NONE &&
        view.world.party.champions[0].load == 10 && caller_floor_owner(&view, 0x1401) == 0);
    M11_GameView_Shutdown(&view);
    return 0;
}

/* Charged F0327 callers: fatal F0238 must cut before F0405, whereas
 * an authentic full-pool NONE returns normally and consumes a charge. */
static int actual_charged_factory_prefix(int action, int fatal)
{
    static M11_GameViewState view;
    static struct DungeonWeapon_Compat weapons[2];
    static unsigned char rawWeapons[8];
    static struct DungeonSensor_Compat sensor;
    static unsigned char rawSensor[8];
    static struct DungeonTeleporter_Compat tp;
    static unsigned char rawTp[6];
    struct DM1_Event_V1 source; struct TimelineEvent_Compat payload;
    int slot = -1;
    CHECK(!paid_fixture(1, fatal ? SOURCE_C14_POOL_SIZE : 128, 1));
    f.things.squareFirstThingCount = f.dungeon.header.squareFirstThingCount = 4;
    f.squares[1] &= (unsigned char)~DUNGEON_SQUARE_MASK_THING_LIST;
    for (int n = 0; n < 4; ++n) f.sft[n] = THING_NONE;
    memset(fullColumns, 0, sizeof(fullColumns));
    memset(weapons, 0, sizeof(weapons)); memset(rawWeapons, 0, sizeof(rawWeapons));
    for (int n = 0; n < 2; ++n) {
        weapons[n].next = THING_ENDOFLIST;
        rawWeapons[n*4] = 0xfe; rawWeapons[n*4+1] = 0xff;
    }
    /* Real independent physical Slot0 and charged action-hand Thing1. */
    weapons[1].type = action == 27 ? 7 : 3; weapons[1].chargeCount = 3;
    rawWeapons[6] = weapons[1].type; rawWeapons[7] = 0x0c;
    f.things.weapons = weapons; f.things.rawThingData[5] = rawWeapons;
    f.things.weaponCount = f.things.thingCounts[5] = f.dungeon.header.thingCounts[5] = 2;
    f.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] = 0x1401;
    if (fatal) {
        /* Source-valid Slot drop through TP to a sensor-first square:
         * deleted old C48 capacity is immediately earned by real F0268. */
        memset(&tp, 0, sizeof(tp)); memset(rawTp, 0, sizeof(rawTp));
        tp.next = THING_ENDOFLIST; tp.scope = 3; tp.targetMapY = tp.targetMapIndex = 1;
        rawTp[0] = 0xfe; rawTp[1] = 0xff; rawTp[2] = 0x20; rawTp[3] = 0x60; rawTp[5] = 1;
        f.things.teleporters = &tp; f.things.rawThingData[1] = rawTp;
        f.things.teleporterCount = f.things.thingCounts[1] = f.dungeon.header.thingCounts[1] = 1;
        memset(&sensor, 0, sizeof(sensor)); memset(rawSensor, 0, sizeof(rawSensor));
        sensor.next = THING_ENDOFLIST; sensor.sensorType = 1;
        sensor.targetMapX = sensor.targetMapY = 1; sensor.localMultiple = 0x84;
        rawSensor[0] = 0xfe; rawSensor[1] = 0xff; rawSensor[2] = 1;
        rawSensor[6] = 0x40; rawSensor[7] = 0x08;
        f.things.sensors = &sensor; f.things.rawThingData[3] = rawSensor;
        f.things.sensorCount = f.things.thingCounts[3] = f.dungeon.header.thingCounts[3] = 1;
        secondSquares[0] = (DUNGEON_ELEMENT_TELEPORTER << 5) | 0x08;
        CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon, &f.things, 0x0400, THING_ENDOFLIST, 1, 0, 0));
        CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon, &f.things, 0x0c00, THING_ENDOFLIST, 1, 0, 1));
        f.dungeon.dm1SensorEditionPolicyBound = f.dungeon.dm1SensorF0268PriorityByEffect = 1;
    }
    for (int n = 0; n < SOURCE_C14_POOL_SIZE; ++n) {
        struct ProjectileCreateInput_Compat input;
        make_launch(&input, 1, fatal ? 1 : 0);
        if (!fatal) input.mapY = 1; /* every candidate is near-party protected */
        if (fatal && !n) {
            input.category = PROJECTILE_CATEGORY_KINETIC;
            input.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW; input.associatedThing = 0x1400;
        }
        CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world, &input, &slot) && slot == n);
    }
    adopt_view(&view);
    CHECK(caller_cold_load(&view));
    int rc = M11_GameView_TriggerNonMeleeActionByIndex(&view, 0, action);
    /* MENU1272 consumes one stamina bit; INVOKE1480 adds128 then6.
     * Literal seed1 samples: bb40e638, af3ec7e3, ff5f14f2. No search. */
    CHECK(view.world.masterRng.seed == (action == 27 ? UINT32_C(0xff5f14f2) : UINT32_C(0xbb40e638)) &&
        view.world.party.champions[0].mana.current == 199 &&
        view.world.party.champions[0].direction == view.world.party.direction &&
        view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] == 0x1401 &&
        !view.leaderHandObjectPresent);
    if (fatal) {
        CHECK(!rc && view.world.pc34NativeTimelineFault == 1 && view.world.gameTick == 100 &&
            view.world.timeline.nowTick == 100 && view.world.timeline.count == SOURCE_C14_POOL_SIZE &&
            /* F0166/F0212 already earned replacement allocation/link before
             * F0238 fails: keep this prefix, not a fictional free slot. */
            view.world.projectiles.count == SOURCE_C14_POOL_SIZE &&
            fullRows[0].slot == 0xff80 && fullRows[0].eventIndex == 0 &&
            fullRows[0].kineticEnergy == (action == 27 ? 171 : 150) && fullRows[0].attack == 90 &&
            weapons[1].chargeCount == 3 && rawWeapons[7] == 0x0c &&
            view.world.party.champions[0].stamina.current == 500 &&
            view.world.projectileDisabledMovementTicks == 0 && c11_owner_count(&view.world, 101) == 0 &&
            caller_floor_owner(&view, 0x1400) == 1);
        for (int n = 0; n < 20; ++n)
            CHECK(view.world.lifecycle.champions[0].skills20[n].experience == 128000);
        CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&view.world.timeline, 0, &source, &payload) &&
            source.type == DM1_EVENT_CORRIDOR && source.priority == 1 &&
            source.map_time == DM1_MAP_TIME_MAKE(1, 100));
    } else {
        CHECK(rc && !view.world.pc34NativeTimelineFault && view.world.gameTick == 101 &&
            view.world.projectiles.count == SOURCE_C14_POOL_SIZE &&
            weapons[1].chargeCount == 2 && rawWeapons[7] == 0x08 &&
            view.world.projectileDisabledMovementTicks == 3 &&
            view.world.party.champions[0].stamina.current < 500 &&
            caller_floor_owner(&view, 0x1400) == 0);
    }
    M11_GameView_Shutdown(&view);
    return 0;
}

int main(void)
{
    struct ThrowPayment born = {0}, noBirth = {0};
    CHECK(!f0165_retained_paid_controls_main());
    CHECK(!actual_charged_factory_prefix(20, 1));
    CHECK(!actual_charged_factory_prefix(27, 1));
    CHECK(!actual_charged_factory_prefix(20, 0));
    CHECK(!actual_charged_factory_prefix(27, 0));
    CHECK(!actual_shoot_prefix());
    CHECK(!actual_leader_levelup_prefix());
    CHECK(!actual_paid_cast_full_pool());
    CHECK(!actual_paid_cast_late_c11_failure());
    CHECK(!actual_public_throw(0, &born));
    CHECK(!actual_public_throw(1, &noBirth));
    CHECK(!actual_action_hand_throw_fallback());
    CHECK(born.rng == noBirth.rng && born.stamina == noBirth.stamina &&
        born.disabled == noBirth.disabled && born.experience == noBirth.experience);
    puts("PASS genuine M11 F0412 reclaim and F0328 physical fallback ownership/payment controls");
    return 0;
}
