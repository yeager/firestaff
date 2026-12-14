/* Derived from the frozen genuine C37/C38 source-order control. Before
 * F0195, one genuine off-party C14 fills the complete original pool. Its
 * simple corridor first flight uses no RNG and is due again at104; real
 * Eye C38 at102 must F0165-delete it before its own C48 birth at103.
 * Existing Eye damage/aspect/RNG/continuation literals remain unchanged.
 * Constructed source inputs, not original-media or full AI coverage. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_v1_skill_experience_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"
#include "dm1_native_c38_source_order_literals.h"

static ResidentTpFixture fixture;
struct SoundRecord {
    struct GameWorld_Compat *world;
    int count, bad, rejectMove;
    DM1SourceSoundRequest_Compat requests[8];
    int queues[8], faults[8], dispatches[8];
    uint32_t rngs[8];
};
static int record_source_sound(void *owner, struct GameWorld_Compat *world,
                               const DM1SourceSoundRequest_Compat *request)
{
    struct SoundRecord *record = owner;
    if (!record || world != record->world || !request || record->count >= 8) return 0;
    int at = record->count++;
    record->requests[at] = *request;
    record->queues[at] = world->timeline.count;
    record->faults[at] = world->pc34NativeTimelineFault;
    record->dispatches[at] = world->pc34NativeDispatchActive;
    record->rngs[at] = world->masterRng.seed;
    if (request->mode != 1 || request->sourceMapIndex != 0 ||
        request->sourceX != 1 || request->gameTick != 102) record->bad = 1;
    /* Invalid-owner failure control, never a muted/unavailable device. */
    return !(record->rejectMove && request->soundIndex == DM1_SND_MOVE_COUATL_WASP);
}
/* Observe the actual allocator phase separately: a retired/free payload
 * may be stale, but original F0166/F0516 clears it before F0212 birth. */
static int actual_c14_allocation_clear(void)
{
    struct DungeonThings_Compat things;
    struct DungeonProjectile_Compat projectile;
    unsigned char raw[8] = {0xff,0xff,0x34,0x12,11,22,1,0};
    const unsigned char expected[8] = {0xfe,0xff,0,0,0,0,0,0};
    memset(&things, 0, sizeof(things));
    memset(&projectile, 0, sizeof(projectile));
    things.loaded = 1;
    things.projectiles = &projectile;
    things.projectileCount = things.thingCounts[THING_TYPE_PROJECTILE] = 1;
    things.rawThingData[THING_TYPE_PROJECTILE] = raw;
    projectile.next = THING_NONE;
    projectile.slot = 0x1234;
    projectile.kineticEnergy = 11;
    projectile.attack = 22;
    projectile.eventIndex = 1;
    unsigned short thing = F0516_DUNGEON_GetUnusedThing_Compat(
        &things, THING_TYPE_PROJECTILE, NULL, NULL);
    RT_CHECK(thing == (THING_TYPE_PROJECTILE << 10) &&
        memcmp(raw, expected, sizeof(raw)) == 0 &&
        projectile.next == THING_ENDOFLIST && projectile.slot == 0 &&
        projectile.kineticEnergy == 0 && projectile.attack == 0 && projectile.eventIndex == 0);
    return 1;
}

static int english_default_fireball(void)
{
    for (int type = 25; type <= 26; ++type) {
        struct DM1GroupBehaviorContext_Compat context = {0};
        struct DM1ActiveGroup_Compat active = {0};
        struct DM1CreatureProjectileAttack_Compat projectile;
        struct RngState_Compat rng = {0};
        context.creatureType = type;
        context.creatureCount = 0;
        context.currentGroupDistanceToParty = 2;
        context.creatureInfo.ranges = 0x6369;
        context.creatureInfo.attack = 210;
        context.creatureInfo.dexterity = 130;
        active.cells = 255;
        RT_CHECK(F0823_DM1_GROUP_ResolveProjectileAttackForSelectedCell_Compat(
            &context, &active, 0, 2, &rng, &projectile));
        RT_CHECK(projectile.shouldLaunch && projectile.projectileThing == 0xff80 &&
            projectile.kineticEnergy == C38_DEFAULT_ENERGY && projectile.attack == 130 &&
            projectile.targetCell == 2 && projectile.useSpellSoundFallback == 1 &&
            rng.seed == C38_DEFAULT_RNG);
        rng.seed = 0;
        RT_CHECK(F0823_DM1_GROUP_ResolveProjectileAttack_Compat(
            &context, &active, 0, &rng, &projectile) &&
            !projectile.shouldLaunch && rng.seed == 0); /* Legacy scope retained. */
    }
    return 1;
}

static int phase(DM1RuntimeContext_Compat *context, struct TickResult_Compat *result)
{
    struct TickInput_Compat input = {0};
    int rc;
    input.command = CMD_NONE;
    memset(result, 0, sizeof(*result));
    rc = F0884_ORCH_ApplySourceFrameCommand_Compat(&fixture.world, &input, result);
    if (rc != ORCH_OK) return rc;
    return F0884_ORCH_EndSourceInputPhaseWithContext_Compat(
        &fixture.world, result, NULL, NULL, NULL, context);
}

static int actual_case(int vectorIndex, int fullContinuation, int rejectMove)
{
    const struct C38Literal *expected = &c38_literals[vectorIndex];
    struct GameWorld_Compat *world = &fixture.world;
    struct ChampionState_Compat *hero;
    struct TickResult_Compat result;
    DM1RuntimeContext_Compat context = {0};
    struct SoundRecord soundRecord = {0};
    DM1SourceSoundRuntime_Compat soundRuntime = {0};
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    DM1RuntimeEventReceipt_Compat receipts[16];
    uint64_t cursor, dropped = 0;
    size_t receiptCount;
    int groupY = expected->packed ? 2 : 1;
    int initialRest = expected->creature == 13 ? 0 : 1;
    int c38Physical = -1, foundC38 = 0, physical = -1;
    int continuationCount = 0, projectileCount = 0, poisonCount = 0;
    int initialHideCount = 0, hideCount = 0;
    int attacks = 0, launches = 0, rc, hpBefore;
    int32_t parryBefore;

    RT_CHECK(rt_init(&fixture, 0));
    fixture.things.teleporterCount = fixture.things.thingCounts[1] =
        fixture.dungeon.header.thingCounts[1] = 0;
    memset(fixture.squares[0], DUNGEON_ELEMENT_CORRIDOR << 5, 9);
    fixture.squares[0][3 + groupY] |= DUNGEON_SQUARE_MASK_THING_LIST;
    fixture.heads[0] = THING_TYPE_GROUP << 10;
    /* Free lifetime starts with stale1. Actual F0516 clears it, then real
     * F0733 writes the final physical slot; no post-admission repair/hook. */
    fixture.c14.eventIndex = 1;
    rt_word(fixture.rawC14 + 6, 1);
    fixture.maps[0].allowedCreatureTypes[0] = (unsigned char)expected->creature;
    fixture.maps[0].difficulty = 1;
    fixture.groups[0].creatureType = (unsigned char)expected->creature;
    fixture.groups[0].direction = DIR_NORTH;
    fixture.groups[0].count = 0;
    fixture.groups[0].cells = expected->packed ? 0 : 255;
    rt_group_raw(&fixture, 0); /* Cold raw/typed declaration, before admission. */
    world->party.mapX = 1;
    world->party.mapY = 0;
    world->party.championCount = expected->alive;
    for (int i = 0; i < CHAMPION_MAX_PARTY; ++i)
        F0600_CHAMPION_InitEmpty_Compat(&world->party.champions[i]);
    hero = &world->party.champions[0];
    if (expected->alive) {
        hero->present = 1;
        hero->cell = 0;
        hero->hp.current = hero->hp.maximum = 200;
        hero->stamina.current = hero->stamina.maximum = 400;
        hero->food = hero->water = 1500;
        for (int i = 0; i < CHAMPION_ATTR_COUNT; ++i)
            hero->attributes[i] = hero->attributeMaximums[i] = 30;
        hero->attributes[CHAMPION_ATTR_DEXTERITY] =
            hero->attributeMaximums[CHAMPION_ATTR_DEXTERITY] = 0;
    }
    RT_CHECK(F0859_LIFECYCLE_Init_Compat(&world->lifecycle, &world->party));
    world->lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT] = 120;
    world->lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MINIMUM] = 10;
    world->lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MAXIMUM] = 120;
    world->partyIsResting = world->lifecycle.rest.isResting = initialRest;
    soundRecord.world = world;
    soundRecord.rejectMove = rejectMove;
    RT_CHECK(!rejectMove || (expected->creature == 13 && !fullContinuation));
    soundRuntime.user = &soundRecord;
    soundRuntime.request = record_source_sound;
    context.sourceSoundRuntime = &soundRuntime;
    context.leaderHandThing = THING_NONE;
    context.f0230I34EProgramAdmitted = 1; /* Declared constructed English owner. */
    context.projectileSourceProfileBound = 1;
    context.projectileSourceProfile = DM1_F0216_SOURCE_PC34;
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(world));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(
        &world->timeline, 100, fullContinuation ? 3 : 32));
    if (fullContinuation) {
        RT_CHECK(vectorIndex == 2 && expected->projectile && expected->alive);
        /* Genuine F0322 stages one damage and C75 due136. F0320 at T100
         * also publishes C12 due105 (CHAMPION.C:1780-1793). Thus three
         * source owners, C75+C12+C38, are needed before the C38 birth.
         * C48 uses the popped C38 slot; only its continuation then fails.
         * No event is manufactured, retimed or repaired after admission. */
        memset(&result, 0, sizeof(result));
        RT_CHECK(F0322_ORCH_PoisonChampionWithContext_Compat(
            world, 0, 2, &result, &context));
        RT_CHECK(world->timeline.count == 1 &&
            world->lifecycle.champions[0].poisonEventCount == 1);
    }
    {
        struct ProjectileCreateInput_Compat occupied;
        int oldSlot = -1;
        memset(&occupied, 0, sizeof(occupied));
        occupied.category = PROJECTILE_CATEGORY_MAGICAL;
        occupied.subtype = PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
        occupied.ownerKind = PROJECTILE_OWNER_CHAMPION;
        occupied.ownerIndex = 0;
        occupied.mapIndex = 1; occupied.mapX = occupied.mapY = 0;
        occupied.cell = 1; occupied.direction = 1;
        occupied.kineticEnergy = 72; occupied.attack = 44;
        occupied.stepEnergy = 3; occupied.currentTick = 100;
        occupied.associatedThing = 0xff83; occupied.firstMoveGraceFlag = 1;
        occupied.attackTypeCode = COMBAT_ATTACK_MAGIC;
        RT_CHECK(F0212_ORCH_CreateSourceProjectile_Compat(world, &occupied, &oldSlot) && oldSlot == 0);
        RT_CHECK(world->projectiles.count == 1 && fixture.c14.eventIndex == 0 &&
            F0890g_ORCH_ValidateF0218ImpactOwner_Compat(world, 0));
    }
    world->masterRng.seed = expected->coldSeed; /* Last cold seed declaration. */
    memset(&result, 0, sizeof(result));
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(world, &result) == 1);
    RT_CHECK(phase(&context, &result) == ORCH_OK);
    RT_CHECK(phase(&context, &result) == ORCH_OK);
    RT_CHECK(world->gameTick == 102 && !world->pc34NativeTimelineFault &&
        world->masterRng.seed == expected->preSeed &&
        world->creatureAI[0].aspect[0] == expected->preAspect &&
        fixture.rawGroups[5] == 0 && world->pc34ActiveGroupSourceSlot[0] == 0);
    for (int first = 0; F0732_TIMELINE_NativeNextSlot_Compat(
            &world->timeline, first, &physical, &source, &payload);
         first = physical + 1) {
        if (source.type == DM1_EVENT_HIDE_DAMAGE_RECEIVED) {
            RT_CHECK(fullContinuation && source.priority == 0 &&
                source.map_time == DM1_MAP_TIME_MAKE(0, 105) &&
                payload.kind == TIMELINE_EVENT_STATUS_TIMEOUT &&
                payload.aux0 == DM1_EVENT_HIDE_DAMAGE_RECEIVED &&
                payload.aux2 == DM1_EVENT_HIDE_DAMAGE_RECEIVED && payload.aux4 == 0 &&
                world->pc34ChampionDamageEvents[0].active &&
                world->pc34ChampionDamageEvents[0].physicalSlot == physical);
            ++initialHideCount;
        }
        if (source.type != DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0) continue;
        RT_CHECK(source.map_time == DM1_MAP_TIME_MAKE(0, 102) &&
            source.b_mapX == 1 && source.b_mapY == groupY &&
            source.priority == expected->priority && payload.aux0 == 0);
        c38Physical = physical;
        ++foundC38;
    }
    RT_CHECK(foundC38 == 1 && c38Physical == 1 && initialHideCount == fullContinuation &&
        soundRecord.count == 0);
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&world->timeline, 0, &source, &payload) &&
        source.type == DM1_EVENT_MOVE_PROJECTILE && source.map_time == DM1_MAP_TIME_MAKE(1, 104) &&
        payload.aux0 == 0 && world->projectiles.entries[0].mapIndex == 1);
    cursor = world->dm1RuntimeEventSequence;
    hpBefore = hero->hp.current;
    parryBefore = world->lifecycle.champions[0].skills20[DM1_SKILL_IDX_PARRY].experience;
    rc = phase(&context, &result);
    fprintf(stderr, "C38_SOURCE vector%d full%d rc%d tick%u fault%d RNG%08x expected%08x aspect%d/%d queue%d sounds%d firstSound%d requestQueue%d\n",
        vectorIndex, fullContinuation, rc, world->gameTick,
        world->pc34NativeTimelineFault, world->masterRng.seed, rejectMove ? expected->aspectSoundSeed : expected->finalSeed,
        world->creatureAI[0].aspect[0], rejectMove ? expected->preAspect : expected->aspect, world->timeline.count,
        soundRecord.count, soundRecord.count ? soundRecord.requests[0].soundIndex : -1,
        soundRecord.count ? soundRecord.queues[0] : -1);
    RT_CHECK(world->masterRng.seed == (rejectMove ? expected->aspectSoundSeed : expected->finalSeed) &&
        world->lifecycle.lastCreatureAttackTime == 102 &&
        world->creatureAI[0].aspect[0] == (rejectMove ? expected->preAspect : expected->aspect) &&
        hero->hp.current == hpBefore &&
        world->lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT] == expected->luck);
    RT_CHECK((fullContinuation || rejectMove) ? (rc != ORCH_OK && world->pc34NativeTimelineFault &&
        world->gameTick == 102 && world->timeline.nowTick == 102 &&
        !world->pc34NativeDispatchActive) :
        (rc == ORCH_OK && !world->pc34NativeTimelineFault && world->gameTick == 103));
    if (expected->alive && !expected->projectile) {
        RT_CHECK(!world->partyIsResting && !world->lifecycle.rest.isResting &&
            world->lifecycle.champions[0].skills20[DM1_SKILL_IDX_PARRY].experience > parryBefore);
    } else RT_CHECK(world->partyIsResting == initialRest && world->lifecycle.rest.isResting == initialRest &&
        world->lifecycle.champions[0].skills20[DM1_SKILL_IDX_PARRY].experience == parryBefore);
    int expectedSounds[2], expectedSoundCount = 0;
    uint32_t expectedSoundSeeds[2];
    if (expected->attackSound >= 0) {
        expectedSoundSeeds[expectedSoundCount] = expected->attackSoundSeed;
        expectedSounds[expectedSoundCount++] = expected->attackSound;
    }
    if (expected->aspectSound >= 0) {
        expectedSoundSeeds[expectedSoundCount] = expected->aspectSoundSeed;
        expectedSounds[expectedSoundCount++] = expected->aspectSound;
    }
    RT_CHECK(!soundRecord.bad && soundRecord.count == expectedSoundCount);
    for (int i = 0; i < expectedSoundCount; ++i) {
        const DM1SourceSoundRequest_Compat *request = &soundRecord.requests[i];
        RT_CHECK(request->soundIndex == expectedSounds[i] && request->mode == 1 &&
            request->gameTick == 102 && request->sourceMapIndex == 0 &&
            request->sourceX == 1 && request->sourceY == groupY &&
            request->partyMapIndex == 0 && request->partyX == 1 && request->partyY == 0 &&
            soundRecord.dispatches[i] == 1 && !soundRecord.faults[i] &&
            soundRecord.rngs[i] == expectedSoundSeeds[i] &&
            soundRecord.queues[i] == (fullContinuation ? 3 : expected->projectile ? 1 : 0));
    }
    /* Bound F0064 callbacks consumed each request synchronously; M11 must
     * not replay it through a later TickResult after this phase/fatal cut. */
    for (int i = 0; i < result.emissionCount; ++i)
        RT_CHECK(result.emissions[i].kind != EMIT_SOUND_REQUEST &&
                 result.emissions[i].kind != EMIT_SOUND_REQUEST_IMMEDIATE);
    receiptCount = DM1_RuntimeEventReceiptsSince_Compat(
        world, &cursor, receipts, 16, &dropped);
    RT_CHECK(!dropped && receiptCount < 16);
    for (size_t i = 0; i < receiptCount; ++i) {
        const DM1RuntimeEventReceipt_Compat *e = &receipts[i];
        if (e->kind == DM1_RUNTIME_EVENT_CREATURE_ATTACK) {
            RT_CHECK(e->groupIndex == 0 && e->creatureIndex == 0 &&
                e->creatureType == expected->creature && e->championIndex == 0 &&
                e->gameTick == 102 && e->damage == 0);
            ++attacks;
        }
        if (e->kind == DM1_RUNTIME_EVENT_CREATURE_PROJECTILE_LAUNCHED) {
            RT_CHECK(e->groupIndex == 0 && e->creatureIndex == 0 &&
                e->creatureType == expected->creature && e->gameTick == 102);
            ++launches;
        }
    }
    RT_CHECK(attacks == (expected->alive && !expected->projectile) &&
        launches == expected->projectile);
    for (int first = 0; F0732_TIMELINE_NativeNextSlot_Compat(
            &world->timeline, first, &physical, &source, &payload);
         first = physical + 1) {
        if (source.type == 33 || source.type == 38) {
            RT_CHECK(!fullContinuation && !rejectMove && source.type == expected->sourceType &&
                source.priority == expected->priority &&
                source.map_time == DM1_MAP_TIME_MAKE(0, expected->due) &&
                source.b_mapX == 1 && source.b_mapY == groupY &&
                (source.c_cell | ((unsigned)source.c_effect << 8)) == (unsigned)expected->ticks &&
                payload.aux0 == 0 && payload.aux1 == expected->creature &&
                payload.aux2 == expected->sourceType && payload.aux3 == expected->ticks);
            ++continuationCount;
        } else if (source.type == DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS) {
            RT_CHECK(expected->projectile && physical == 0 /* actual deleted off-party C14 EVENT, not popped C38 */ &&
                source.map_time == DM1_MAP_TIME_MAKE(0, 103) &&
                fixture.c14.eventIndex == (unsigned)physical &&
                rt_read(fixture.rawC14 + 6) == (unsigned)physical &&
                fixture.c14.slot == expected->projectileThing &&
                fixture.c14.kineticEnergy == expected->kineticEnergy &&
                fixture.c14.attack == 80 &&
                world->projectiles.entries[0].slotIndex == 0 &&
                world->projectiles.entries[0].reserved3 == 1 &&
                world->projectiles.entries[0].cell == expected->targetCell);
            ++projectileCount;
        } else if (source.type == DM1_EVENT_HIDE_DAMAGE_RECEIVED) {
            RT_CHECK(fullContinuation && source.priority == 0 &&
                source.map_time == DM1_MAP_TIME_MAKE(0, 105) &&
                payload.kind == TIMELINE_EVENT_STATUS_TIMEOUT &&
                payload.aux0 == DM1_EVENT_HIDE_DAMAGE_RECEIVED &&
                payload.aux2 == DM1_EVENT_HIDE_DAMAGE_RECEIVED && payload.aux4 == 0 &&
                world->pc34ChampionDamageEvents[0].active &&
                world->pc34ChampionDamageEvents[0].physicalSlot == physical);
            ++hideCount;
        } else {
            RT_CHECK(fullContinuation && source.type == DM1_EVENT_POISON_CHAMPION &&
                source.map_time == DM1_MAP_TIME_MAKE(0, 136));
            ++poisonCount;
        }
    }
    RT_CHECK(continuationCount == (!fullContinuation && !rejectMove) &&
        projectileCount == expected->projectile && poisonCount == fullContinuation &&
        hideCount == fullContinuation &&
        rt_group_owners(&fixture, 0, 1, groupY) == 1 && rt_ai_owners(&fixture) == 1 &&
        fixture.groups[0].health[0] == 100 && fixture.rawGroups[5] == 0 &&
        F0729a_TIMELINE_ValidateNativePC34_Compat(&world->timeline));
    return 1;
}

int main(void)
{
    if (!actual_c14_allocation_clear() || !english_default_fireball()) return 1;
    if (!actual_case(2, 0, 0)) return 1;
    puts("PASS genuine native C37/C38 Eye full C14 pool F0165 source reclaim");
    return 0;
}
