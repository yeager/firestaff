/* Source F0252 must test the EVENT destination blocker before F0267 can
 * inspect its teleporter/pit. ReDMCSB 2021 TIMELINE.C:1527-1534,1565-1567.
 * Constructed runtime fixture, not original-media campaign evidence. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_v1_f0267_group_physical_pc34_compat.h"
#include "dm1_v1_group_active_state_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"

static ResidentTpFixture f;
static struct TickResult_Compat result;
static struct DungeonGroup_Compat groupBefore;
static unsigned char rawGroupBefore[16], squaresBefore[2][9], rawTpBefore[6];
static unsigned short headsBefore[8], columnsBefore[7];
static struct RngState_Compat rngBefore;

typedef struct F0252SoundProbe {
    int calls;
    int bad;
    int expectedX, expectedY;
    int partyX, partyY;
    DM1SourceSoundRequest_Compat first;
} F0252SoundProbe;

static F0252SoundProbe soundProbe;

static int observe_pre_move_buzz(void *owner, struct GameWorld_Compat *world,
                                 const DM1SourceSoundRequest_Compat *request)
{
    F0252SoundProbe *probe = owner;
    if (owner != &soundProbe || world != &f.world || !request) return 0;
    if (probe->calls == 0) probe->first = *request;
    ++probe->calls;
    if (probe->calls != 1 || request->gameTick != 107 ||
        request->soundIndex != DM1_SND_BUZZ || request->mode != 1 ||
        request->sourceMapIndex != 0 || request->sourceX != probe->expectedX ||
        request->sourceY != probe->expectedY || request->partyMapIndex != 0 ||
        request->partyX != probe->partyX || request->partyY != probe->partyY ||
        memcmp(&f.groups[0], &groupBefore, sizeof(groupBefore)) ||
        memcmp(f.rawGroups, rawGroupBefore, sizeof(rawGroupBefore)) ||
        memcmp(f.squares, squaresBefore, sizeof(squaresBefore)) ||
        memcmp(f.rawTp, rawTpBefore, sizeof(rawTpBefore)) ||
        rt_ai_owners(&f) != 0 || result.emissionCount != 0) {
        probe->bad = 1;
        return 0;
    }
    return 1;
}

static void snapshot_detached_state(void)
{
    memcpy(&groupBefore, &f.groups[0], sizeof(groupBefore));
    memcpy(rawGroupBefore, f.rawGroups, sizeof(rawGroupBefore));
    memcpy(squaresBefore, f.squares, sizeof(squaresBefore));
    memcpy(rawTpBefore, f.rawTp, sizeof(rawTpBefore));
    memcpy(headsBefore, f.heads, sizeof(headsBefore));
    memcpy(columnsBefore, f.columns, sizeof(columnsBefore));
    memcpy(&rngBefore, &f.world.masterRng, sizeof(rngBefore));
}

static int dispatch_with_buzz_observer(int expectedX, int expectedY)
{
    DM1RuntimeContext_Compat context;
    DM1SourceSoundRuntime_Compat audio;
    memset(&soundProbe, 0, sizeof(soundProbe));
    soundProbe.expectedX = expectedX;
    soundProbe.expectedY = expectedY;
    soundProbe.partyX = f.world.party.mapX;
    soundProbe.partyY = f.world.party.mapY;
    memset(&context, 0, sizeof(context));
    memset(&audio, 0, sizeof(audio));
    audio.user = &soundProbe;
    audio.request = observe_pre_move_buzz;
    context.sourceSoundRuntime = &audio;
    context.projectileSourceProfileBound = 1;
    context.projectileSourceProfile = DM1_F0216_SOURCE_PC34;
    if (f.world.timeline.nowTick > 107 || !F0724_TIMELINE_Tick_Compat(
            &f.world.timeline, 107 - f.world.timeline.nowTick)) return -1;
    f.world.gameTick = 107;
    memset(&result, 0, sizeof(result));
    return F0887_ORCH_DispatchTimelineEventsWithContext_Compat(
        &f.world, &result, &context);
}

#define EXPECT(c, message) do { if (!(c)) { \
    fprintf(stderr, "FAIL C%d: %s\n", audible ? 61 : 60, message); ok = 0; \
} } while (0)

static int move_group(int sourceX, int sourceY, int destinationX, int destinationY,
                      int expectedSourceReturn)
{
    DM1_F0267GroupPhysicalRequestPc34 request;
    int sourceReturn = -1;
    memset(&request, 0, sizeof(request));
    memset(&result, 0, sizeof(result));
    request.groupThing = THING_TYPE_GROUP << 10;
    request.sourceMapX = sourceX;
    request.sourceMapY = sourceY;
    request.destinationMapX = destinationX;
    request.destinationMapY = destinationY;
    return F0267_DM1_GROUP_MovePhysicalWithContext_Compat(
        &f.world, &request, &result, NULL, &sourceReturn) &&
        sourceReturn == expectedSourceReturn;
}

static int prepare_detached_retry(int audible, struct TimelineEvent_Compat* expected)
{
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat event;
    const unsigned short groupThing = THING_TYPE_GROUP << 10;
    RT_CHECK(rt_init(&f, 0));
    /* The existing loaded compact fixture supplies a real C04/ACTIVE/SFT
     * owner on the closed teleporter at (1,1). Move it away, then make the
     * party block a real return: F0267 must detach C04 and create C60. */
    RT_CHECK(move_group(1, 1, 1, 0, 0));
    RT_CHECK(rt_group_owners(&f, 0, 1, 0) == 1);
    f.world.party.mapX = f.world.party.mapY = 1;
    RT_CHECK(move_group(1, 0, 1, 1, 1));
    RT_CHECK(f.world.timeline.count == 1 &&
        f.world.timeline.events[0].kind == TIMELINE_EVENT_MOVE_GROUP_SILENT &&
        f.world.timeline.events[0].fireAtTick == 105 &&
        f.world.timeline.events[0].mapX == 1 && f.world.timeline.events[0].mapY == 1 &&
        f.world.timeline.events[0].aux1 == groupThing);
    RT_CHECK(f.groups[0].next == THING_ENDOFLIST && rt_read(f.rawGroups) == THING_ENDOFLIST &&
        rt_group_owners(&f, 0, 1, 0) == 0 && rt_group_owners(&f, 0, 1, 1) == 0 &&
        rt_ai_owners(&f) == 0);

    /* A creature-only teleporter can be open while the party remains on
     * its square. This explicit synthetic input state is the subject of
     * F0252; no callback substitutes for its real runtime consumer. */
    f.tp.scope = 1;
    rt_word(f.rawTp + 2, (rt_read(f.rawTp + 2) & ~(3u << 13)) | (1u << 13));
    f.squares[0][4] |= 8;
    RT_CHECK(f.tp.targetMapX == 1 && f.tp.targetMapY == 0 && f.tp.targetMapIndex == 0 &&
        rt_group_owners(&f, 0, 1, 0) == 0 &&
        f.world.party.mapX == 1 && f.world.party.mapY == 1);

    /* The C60 case retains the actual producer's payload. For C61 use the
     * exact source F0265 record for the same authenticated detached C04;
     * this is consumer coverage, not a claim about a C61 producer route. */
    event = f.world.timeline.events[0];
    RT_CHECK(dm1v1_f0265_build_move_group_event(100, 0, 1, 1,
        groupThing, audible, &source));
    event.kind = audible ? TIMELINE_EVENT_MOVE_GROUP_AUDIBLE : TIMELINE_EVENT_MOVE_GROUP_SILENT;
    event.fireAtTick = DM1_MAP_TIME_TIME(source.map_time);
    event.mapIndex = DM1_MAP_TIME_MAP(source.map_time);
    event.mapX = source.b_mapX;
    event.mapY = source.b_mapY;
    event.aux1 = source.c_cell | ((unsigned)source.c_effect << 8);
    event.aux2 = source.type;
    RT_CHECK(F0720_TIMELINE_Init_Compat(&f.world.timeline, f.world.gameTick));
    RT_CHECK(F0721_TIMELINE_Schedule_Compat(&f.world.timeline, &event));
    *expected = event;
    /* At T107 the consumed EVENT is overdue by two ticks. F0252 adds
     * five to its own Map_Time, yielding T110, not current GameTime+5. */
    expected->fireAtTick = 110;
    groupBefore = f.groups[0];
    memcpy(rawGroupBefore, f.rawGroups, sizeof(rawGroupBefore));
    memcpy(squaresBefore, f.squares, sizeof(squaresBefore));
    memcpy(rawTpBefore, f.rawTp, sizeof(rawTpBefore));
    memcpy(headsBefore, f.heads, sizeof(headsBefore));
    memcpy(columnsBefore, f.columns, sizeof(columnsBefore));
    rngBefore = f.world.masterRng;
    return 1;
}

static int run_blocked_teleporter(int audible)
{
    struct TimelineEvent_Compat expected;
    int ok = 1, dispatched;
    if (!prepare_detached_retry(audible, &expected)) return 0;
    dispatched = rt_dispatch(&f, 107, &result);
    EXPECT(dispatched == 1, "actual F0887 consumes exactly the overdue C60/C61");
    EXPECT(f.world.timeline.count == 1 &&
        !memcmp(&f.world.timeline.events[0], &expected, sizeof(expected)),
        "blocked EVENT is copied and requeued at EVENT time+5 (T110), retaining its original destination");
    EXPECT(!memcmp(&f.groups[0], &groupBefore, sizeof(groupBefore)) &&
        !memcmp(f.rawGroups, rawGroupBefore, sizeof(rawGroupBefore)),
        "F0252 does not rotate, relocate, damage or rewrite the blocked detached C04");
    EXPECT(!memcmp(f.heads, headsBefore, sizeof(headsBefore)) &&
        !memcmp(f.columns, columnsBefore, sizeof(columnsBefore)) &&
        !memcmp(f.squares, squaresBefore, sizeof(squaresBefore)) &&
        !memcmp(f.rawTp, rawTpBefore, sizeof(rawTpBefore)),
        "blocked retry leaves the physical SFT, columns, square flags and C01 unchanged");
    EXPECT(rt_group_owners(&f, 0, 1, 1) == 0 && rt_group_owners(&f, 0, 1, 0) == 0 &&
        rt_ai_owners(&f) == 0,
        "the party blocker prevents TP resolution and ACTIVE insertion at its otherwise-free target");
    EXPECT(!memcmp(&f.world.masterRng, &rngBefore, sizeof(rngBefore)),
        "non-Chaos blocked retry consumes no RNG");
    EXPECT(result.emissionCount == 0,
        "blocked C60/C61 emits no buzz or movement sound before F0267 admission");
    if (!ok) return 0;

    expected.fireAtTick = 115;
    dispatched = rt_dispatch(&f, 110, &result);
    EXPECT(dispatched == 1 && f.world.timeline.count == 1 &&
        !memcmp(&f.world.timeline.events[0], &expected, sizeof(expected)),
        "a second blocked retry preserves the same EVENT owner and requeues at T115");
    EXPECT(rt_group_owners(&f, 0, 1, 0) == 0 && rt_ai_owners(&f) == 0 &&
        !memcmp(&f.world.masterRng, &rngBefore, sizeof(rngBefore)) && result.emissionCount == 0,
        "repeated blocked retry remains detached, silent and RNG-neutral");
    return ok;
}

static int run_clear_audible_teleporter(int teleporterAudible)
{
    struct TimelineEvent_Compat ignoredRetry;
    int audible = 1;
    int ok = 1, buzzes = 0;
    RT_CHECK(prepare_detached_retry(1, &ignoredRetry));
    f.world.party.mapX = f.world.party.mapY = 2;
    f.tp.audible = (unsigned char)teleporterAudible;
    rt_word(f.rawTp + 2, (rt_read(f.rawTp + 2) & ~(1u << 15)) |
                            ((unsigned)teleporterAudible << 15));
    snapshot_detached_state();
    EXPECT(dispatch_with_buzz_observer(1, 1) == 1,
        "clear C61 dispatches once through the real teleporter route");
    EXPECT(soundProbe.calls == 1 && !soundProbe.bad &&
        soundProbe.first.sourceX == 1 && soundProbe.first.sourceY == 1,
        "F0252's first mode1 buzz belongs to admitted EVENT Bxy before F0267 transforms it");
    EXPECT(rt_group_owners(&f, 0, 1, 1) == 0 && rt_group_owners(&f, 0, 1, 0) == 1 &&
        rt_ai_owners(&f) == 1,
        "clear C61 inserts the detached group at the actual TP target");
    EXPECT(f.groups[0].health[0] == 100 && rt_read(f.rawGroups + 6) == 100 &&
        f.groups[0].direction == ((groupBefore.direction + 1) & 3),
        "the admitted TP performs its one real quarter-turn without damaging the group");
    for (int i = 0; i < result.emissionCount; ++i) {
        const struct TickEmission_Compat *emission = &result.emissions[i];
        if (emission->kind != EMIT_SOUND_REQUEST || emission->payload[0] != DM1_SND_BUZZ)
            continue;
        ++buzzes;
        EXPECT(emission->payload[1] == 1 && emission->payload[2] == 0 &&
            emission->payload[3] == 0,
            "the separate TP buzz belongs to its transformed destination, not the C61 origin");
    }
    EXPECT(buzzes == teleporterAudible,
        "only an audible TP adds a separate target buzz; the bound C61 callback is not emitted twice");
    if (ok) printf("PASS clear C61 original Bxy buzz then TP audible%d target buzz\n", teleporterAudible);
    return ok;
}

static int select_chaos_random_branch(int success, struct RngState_Compat *before,
                                     struct RngState_Compat *after)
{
    for (unsigned seed = 1; seed <= 4096; ++seed) {
        struct RngState_Compat candidate, oracle;
        F0730_COMBAT_RngInit_Compat(&candidate, seed);
        memcpy(&oracle, &candidate, sizeof(oracle));
        int gate = F0732_COMBAT_RngRandom_Compat(&oracle, 4);
        if (!success && gate != 0) {
            memcpy(before, &candidate, sizeof(*before));
            memcpy(after, &oracle, sizeof(*after));
            return 1;
        }
        /* TIMELINE.C F0252:1541-1553 maps direction0 to X-1.
         * Only a successful gate may consume this second source draw. */
        if (success && gate == 0 && F0732_COMBAT_RngRandom_Compat(&oracle, 4) == 0) {
            memcpy(before, &candidate, sizeof(*before));
            memcpy(after, &oracle, sizeof(*after));
            return 1;
        }
    }
    return 0;
}

static int run_chaos_blocked_random_branch(int audible, int success)
{
    struct TimelineEvent_Compat expectedRetry;
    struct RngState_Compat expectedRng;
    int ok = 1;
    RT_CHECK(prepare_detached_retry(audible, &expectedRetry));
    /* Consumer fixture: the real detached C04 and copied C60/C61 owner stay
     * the same, while this source input state selects C23 Lord Chaos. A
     * new corridor at (0,1) supplies an allowed unoccupied adjacent square
     * distinct from both EVENT Bxy(1,1) and the TP target(1,0). */
    f.groups[0].creatureType = CREATURE_TYPE_LORD_CHAOS;
    rt_group_raw(&f, 0);
    f.maps[0].allowedCreatureTypes[0] = CREATURE_TYPE_LORD_CHAOS;
    f.squares[0][1] = (unsigned char)(DUNGEON_ELEMENT_CORRIDOR << 5);
    RT_CHECK(rt_group_owners(&f, 0, 0, 1) == 0 &&
        f.world.party.mapX == 1 && f.world.party.mapY == 1);
    RT_CHECK(select_chaos_random_branch(success, &f.world.masterRng, &expectedRng));
    snapshot_detached_state();
    if (success) {
        struct DM1ActiveGroup_Compat active;
        struct DM1CreatureInfo_Compat info;
        DM1_V1_F0179_CreatureAspectUpdateReceipt_PC34 aspect;
        /* F0183 admission after the successful source F0267 consumes its
         * own animation RNG. Include that genuine component in the oracle,
         * separately from F0252's gate and direction draws. */
        memset(&active, 0, sizeof(active));
        active.groupThingIndex = 0;
        RT_CHECK(F0890d_ORCH_GetCreatureInfoForWorld_Compat(
            &f.world, CREATURE_TYPE_LORD_CHAOS, &info));
        RT_CHECK(F0179_DM1_GROUP_GetCreatureAspectUpdateTime_Compat(
            &active, &f.groups[0], &info, -1, 0, 107, &expectedRng, &aspect) && aspect.valid);
    }
    EXPECT(dispatch_with_buzz_observer(0, 1) == 1,
        "actual F0252 dispatch consumes the blocked Chaos EVENT once");
    EXPECT(!memcmp(&f.world.masterRng, &expectedRng, sizeof(expectedRng)),
        "Chaos gate failure draws once; success draws a direction before F0267 and actual F0183 animation");
    if (success) {
        EXPECT(rt_group_owners(&f, 0, 0, 1) == 1 && rt_group_owners(&f, 0, 1, 0) == 0 &&
            rt_group_owners(&f, 0, 1, 1) == 0 && rt_ai_owners(&f) == 1,
            "successful Chaos retry enters the chosen adjacent corridor, not the original TP target");
        EXPECT(f.groups[0].direction == groupBefore.direction &&
            f.groups[0].health[0] == 100 && rt_read(f.rawGroups + 6) == 100,
            "Chaos's adjacent corridor insertion must not apply the original TP's rotation or fall damage");
        EXPECT(f.world.timeline.count == 1 &&
            f.world.timeline.events[0].kind == TIMELINE_EVENT_CREATURE_REACTION &&
            f.world.timeline.events[0].aux2 == DM1_EVENT_UPDATE_BEHAVIOR_GROUP &&
            f.world.timeline.events[0].fireAtTick == 108 &&
            f.world.timeline.events[0].mapX == 0 && f.world.timeline.events[0].mapY == 1,
            "successful source insertion schedules its real F0180 C37 at the adjacent square");
        EXPECT(soundProbe.calls == audible && !soundProbe.bad,
            "C61 buzzes at the admitted Chaos adjacent square; C60 remains silent");
    } else {
        EXPECT(f.world.timeline.count == 1 &&
            !memcmp(&f.world.timeline.events[0], &expectedRetry, sizeof(expectedRetry)),
            "failed Chaos random gate preserves original EVENT and retries at EVENT time+5");
        EXPECT(!memcmp(&f.groups[0], &groupBefore, sizeof(groupBefore)) &&
            !memcmp(f.rawGroups, rawGroupBefore, sizeof(rawGroupBefore)) &&
            !memcmp(f.heads, headsBefore, sizeof(headsBefore)) &&
            !memcmp(f.columns, columnsBefore, sizeof(columnsBefore)) &&
            !memcmp(f.squares, squaresBefore, sizeof(squaresBefore)) &&
            !memcmp(f.rawTp, rawTpBefore, sizeof(rawTpBefore)) && rt_ai_owners(&f) == 0,
            "failed Chaos random gate leaves the detached owner and environment unchanged");
        EXPECT(soundProbe.calls == 0 && result.emissionCount == 0,
            "failed Chaos random gate emits no C61 or TP buzz");
    }
    if (ok) printf("PASS blocked Chaos C%d random %s\n", audible ? 61 : 60,
                   success ? "adjacent success" : "gate failure");
    return ok;
}

static int run_native_off_map_retry(void)
{
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    int physical = -1;
    RT_CHECK(rt_init(&f, 0));
    /* A second resident C04 blocks the teleporter on a different map. */
    f.groups[1] = f.groups[0];
    rt_group_raw(&f, 1);
    f.things.groupCount = f.things.thingCounts[THING_TYPE_GROUP] =
        f.dungeon.header.thingCounts[THING_TYPE_GROUP] = 2;
    f.squares[1][3] |= DUNGEON_SQUARE_MASK_THING_LIST;
    f.heads[1] = (THING_TYPE_GROUP << 10) | 1;
    f.columns[4] = 1;
    f.columns[5] = 2;
    f.squares[0][4] |= 8;
    f.tp.targetMapIndex = 1;
    f.tp.audible = 1;
    rt_word(f.rawTp + 2, rt_read(f.rawTp + 2) | (1u << 15));
    rt_word(f.rawTp + 4, 1u << 8);
    RT_CHECK(F0859_LIFECYCLE_Init_Compat(&f.world.lifecycle, &f.world.party));
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline, 100, 32));
    memset(&result, 0, sizeof(result));
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world, &result) == 1);
    RT_CHECK(move_group(1, 1, 1, 1, 1));
    RT_CHECK(F0735_TIMELINE_NativePeek_Compat(&f.world.timeline, &physical, &source, &payload));
    RT_CHECK(source.type == DM1_EVENT_MOVE_GROUP_AUDIBLE && source.map_time == DM1_MAP_TIME_MAKE(1, 105) &&
        payload.mapIndex == 1 && payload.mapX == 1 && payload.mapY == 0 && payload.aux0 == 0);
    RT_CHECK(rt_group_owners(&f, 0, 1, 1) == 0 && rt_group_owners(&f, 1, 1, 0) == 0 &&
        rt_ai_owners(&f) == 0 && f.groups[0].next == THING_ENDOFLIST);
    RT_CHECK(F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon, &f.things, 1, 1, 0) ==
        ((THING_TYPE_GROUP << 10) | 1) && f.groups[1].health[0] == 100);
    RT_CHECK(F0724_TIMELINE_Tick_Compat(&f.world.timeline, 5));
    RT_CHECK(rt_dispatch(&f, 105, &result) == 1 && !f.world.pc34NativeTimelineFault);
    RT_CHECK(F0735_TIMELINE_NativePeek_Compat(&f.world.timeline, &physical, &source, &payload));
    RT_CHECK(source.type == DM1_EVENT_MOVE_GROUP_AUDIBLE && source.map_time == DM1_MAP_TIME_MAKE(1, 110) &&
        payload.mapIndex == 1 && payload.aux0 == 0 && result.emissionCount == 0 &&
        rt_group_owners(&f, 1, 1, 0) == 0 && rt_ai_owners(&f) == 0);
    RT_CHECK(F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon, &f.things, 1, 1, 0) ==
        ((THING_TYPE_GROUP << 10) | 1) && f.groups[1].health[0] == 100);
    puts("PASS off-map C61 remains detached and retries while the destination group blocks it");
    return 1;
}

static int run_native_full_pool_producer(void)
{
    struct DM1_Event_V1 source, popped;
    struct TimelineEvent_Compat payload, poppedPayload;
    DM1_F0267GroupPhysicalRequestPc34 move;
    int physical = -1, sourceReturn = -1;
    RT_CHECK(rt_init(&f, 0));
    RT_CHECK(F0859_LIFECYCLE_Init_Compat(&f.world.lifecycle, &f.world.party));
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline, 100, 1));
    memset(&result, 0, sizeof(result));
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world, &result) == 1);
    /* A constructed full-pool cut. Pop the genuine C37 as its caller would
     * before moving, then occupy the only slot with an unrelated C70. */
    RT_CHECK(F0736_TIMELINE_NativePop_Compat(&f.world.timeline, &physical, &popped, &poppedPayload));
    RT_CHECK(popped.type == DM1_EVENT_UPDATE_BEHAVIOR_GROUP);
    memset(&source, 0, sizeof(source));
    memset(&payload, 0, sizeof(payload));
    source.type = DM1_EVENT_LIGHT;
    source.map_time = DM1_MAP_TIME_MAKE(0, 200);
    source.b_mapX = 5;
    payload.kind = TIMELINE_EVENT_MAGIC_LIGHT_DECAY;
    payload.fireAtTick = 200;
    payload.aux0 = 5;
    payload.aux1 = DM1_EVENT_LIGHT;
    RT_CHECK(F0733_TIMELINE_NativeSchedule_Compat(&f.world.timeline, &source, &payload, &physical));
    f.world.party.mapX = 2;
    f.world.party.mapY = 0;
    f.squares[0][6] = DUNGEON_ELEMENT_CORRIDOR << 5;
    f.squares[0][4] |= 8;
    f.tp.targetMapX = 2;
    f.tp.audible = 1;
    rt_word(f.rawTp + 2, (rt_read(f.rawTp + 2) & ~31u) | 2u | (1u << 15));
    memset(&move, 0, sizeof(move));
    move.groupThing = THING_TYPE_GROUP << 10;
    move.sourceMapX = move.sourceMapY = 1;
    move.destinationMapX = move.destinationMapY = 1;
    memset(&result, 0, sizeof(result));
    RT_CHECK(!F0267_DM1_GROUP_MovePhysicalWithContext_Compat(
        &f.world, &move, &result, NULL, &sourceReturn));
    RT_CHECK(f.world.pc34NativeTimelineFault && f.world.timeline.count == 1);
    RT_CHECK(F0735_TIMELINE_NativePeek_Compat(&f.world.timeline, &physical, &popped, &poppedPayload));
    RT_CHECK(!memcmp(&source, &popped, sizeof(source)) && !memcmp(&payload, &poppedPayload, sizeof(payload)));
    RT_CHECK(rt_group_owners(&f, 0, 1, 1) == 0 && rt_group_owners(&f, 0, 2, 0) == 0 &&
        rt_ai_owners(&f) == 0 && f.groups[0].next == THING_ENDOFLIST);
    puts("PASS full native pool preserves detached C04 and unrelated EVENT at C61 publication failure");
    return 1;
}

static int run_produced_audible_retry(int native)
{
    struct TimelineEvent_Compat expected;
    int ok = 1, audible = 1;
    RT_CHECK(rt_init(&f, 0));
    if (native) {
        RT_CHECK(F0859_LIFECYCLE_Init_Compat(&f.world.lifecycle, &f.world.party));
        RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
        RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline, 100, 32));
        RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world, &result) == 1);
    }
    /* A resident on the teleporter attempts its own square. The open
     * teleporter transforms the destination into the party's square. */
    RT_CHECK(rt_group_owners(&f, 0, 1, 1) == 1);
    f.world.party.mapX = 2;
    f.world.party.mapY = 0;
    f.squares[0][6] = DUNGEON_ELEMENT_CORRIDOR << 5;
    f.tp.targetMapX = 2;
    f.tp.audible = 1;
    f.squares[0][4] |= 8;
    rt_word(f.rawTp + 2, (rt_read(f.rawTp + 2) & ~31u) | 2u | (1u << 15));
    RT_CHECK(move_group(1, 1, 1, 1, 1));
    EXPECT(f.world.timeline.count == 1 &&
        f.world.timeline.events[0].kind == TIMELINE_EVENT_MOVE_GROUP_AUDIBLE &&
        f.world.timeline.events[0].fireAtTick == 105 &&
        f.world.timeline.events[0].mapX == 2 &&
        f.world.timeline.events[0].mapY == 0 &&
        f.world.timeline.events[0].aux1 == (THING_TYPE_GROUP << 10) &&
        f.world.timeline.events[0].aux2 == DM1_EVENT_MOVE_GROUP_AUDIBLE,
        "audible teleporter creates C61 at its transformed blocked destination");
    EXPECT(rt_group_owners(&f, 0, 1, 1) == 0 &&
        rt_group_owners(&f, 0, 2, 0) == 0 && rt_ai_owners(&f) == 0,
        "the physical producer detaches the group and retires ACTIVE");
    if (native) {
        struct DM1_Event_V1 source;
        struct TimelineEvent_Compat payload;
        int physical = -1;
        EXPECT(F0735_TIMELINE_NativePeek_Compat(&f.world.timeline, &physical, &source, &payload) &&
            source.type == DM1_EVENT_MOVE_GROUP_AUDIBLE && source.priority == 0 &&
            source.map_time == DM1_MAP_TIME_MAKE(0, 105) && source.b_mapX == 2 &&
            source.b_mapY == 0 && (source.c_cell | ((unsigned)source.c_effect << 8)) ==
                (THING_TYPE_GROUP << 10) && payload.kind == TIMELINE_EVENT_MOVE_GROUP_AUDIBLE,
            "native physical EVENT retains the exact C61 source fields");
    }
    if (!ok) return 0;
    expected = f.world.timeline.events[0];
    expected.fireAtTick += 5;
    if (native) RT_CHECK(F0724_TIMELINE_Tick_Compat(&f.world.timeline, 5));
    {
        int dispatched = rt_dispatch(&f, 105, &result);
        if (dispatched != 1) fprintf(stderr, "C61 dispatch%d native%d fault%d count%d\n", dispatched, native, f.world.pc34NativeTimelineFault, f.world.timeline.count);
        RT_CHECK(dispatched == 1);
    }
    EXPECT(f.world.timeline.count == 1 &&
        !memcmp(&f.world.timeline.events[0], &expected, sizeof(expected)) &&
        result.emissionCount == 0,
        "the produced C61 retries silently while the party blocks its target");
    if (native) {
        struct DM1_Event_V1 source;
        struct TimelineEvent_Compat payload;
        int physical = -1;
        EXPECT(F0735_TIMELINE_NativePeek_Compat(&f.world.timeline, &physical, &source, &payload) &&
            source.type == DM1_EVENT_MOVE_GROUP_AUDIBLE && source.map_time == DM1_MAP_TIME_MAKE(0, 110) &&
            source.b_mapX == 2 && source.b_mapY == 0 &&
            (source.c_cell | ((unsigned)source.c_effect << 8)) == (THING_TYPE_GROUP << 10),
            "native retry retains the source EVENT payload and advances its deadline");
    }
    if (!ok) return 0;
    f.world.party.mapX = f.world.party.mapY = 2;
    if (native) RT_CHECK(F0724_TIMELINE_Tick_Compat(&f.world.timeline, 5));
    RT_CHECK(rt_dispatch(&f, 110, &result) == 1);
    EXPECT(rt_group_owners(&f, 0, 2, 0) == 1 && rt_ai_owners(&f) == 1,
        "the produced C61 lands through F0252 after the party moves");
    if (ok) printf("PASS physical audible TP produces, retries and lands C61 native%d\n", native);
    return ok;
}

int main(void)
{
    if (!run_native_off_map_retry()) return 1;
    if (!run_native_full_pool_producer()) return 1;
    if (!run_produced_audible_retry(0) || !run_produced_audible_retry(1)) return 1;
    int silent = run_blocked_teleporter(0);
    int audible = run_blocked_teleporter(1);
    if (!silent || !audible) return 1;
    for (int tpAudible = 0; tpAudible < 2; ++tpAudible)
        if (!run_clear_audible_teleporter(tpAudible)) return 1;
    for (int chaosAudible = 0; chaosAudible < 2; ++chaosAudible)
        for (int success = 0; success < 2; ++success)
            if (!run_chaos_blocked_random_branch(chaosAudible, success)) return 1;
    puts("PASS source F0252 C60/C61 blocker precedes teleporter resolution and retains copied-EVENT retry time");
    return 0;
}
