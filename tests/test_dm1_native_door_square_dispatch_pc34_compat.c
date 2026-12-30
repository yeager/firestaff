/* Source-shaped native consumers, not original-media campaign evidence.
 * TIMELINE.C F0239 frees before dispatch; F0244 requeues the SAME EVENT,
 * F0241:803-815 rattles on the final step, F0242 retains blocked TOGGLE. */
#define main native_group_dispatch_fixture_unused_main
#include "test_dm1_native_group_continuation_pc34_compat.c"
#undef main
#include "dm1_pc34_door_square_native_timeline.h"
#include "dm1_v1_sound_pc34_compat.h"

static struct DungeonDoor_Compat sourceDoor;
static unsigned char sourceDoorRaw[4];
static struct TickResult_Compat dispatchResult;
static int rattleCalls, badSound, preludeCalls;

static int observe_rattle(void *owner, struct GameWorld_Compat *world,
                           const DM1SourceSoundRequest_Compat *request)
{
    (void)owner;
    if (!request || world != &f.world || request->soundIndex != DM1_SND_DOOR_RATTLE ||
        request->mode != 1 || request->sourceMapIndex != 0 ||
        request->sourceX != 0 || request->sourceY != 1 ||
        request->gameTick != f.world.gameTick) badSound = 1;
    ++rattleCalls;
    return !badSound;
}
static void count_phase_callback(void *owner)
{
    (void)owner;
    ++preludeCalls;
}
static DM1RuntimeContext_Compat dispatch_context(DM1SourceSoundRuntime_Compat *audio)
{
    DM1RuntimeContext_Compat c;
    memset(&c, 0, sizeof(c));
    c.projectileSourceProfileBound = 1;
    c.projectileSourceProfile = DM1_F0216_SOURCE_PC34;
    c.sourceSoundRuntime = audio;
    return c;
}
static int set_clock(unsigned tick)
{
    RT_CHECK(tick >= f.world.timeline.nowTick &&
             F0724_TIMELINE_Tick_Compat(&f.world.timeline, tick - f.world.timeline.nowTick));
    f.world.gameTick = tick;
    return 1;
}
static int prepare_dispatch_fixture(void)
{
    struct DM1_Event_V1 raw;
    struct TimelineEvent_Compat host;
    RT_CHECK(prepare_sparse_native_owners());
    RT_CHECK(F0734_TIMELINE_NativeRemove_Compat(&f.world.timeline, 0, NULL, NULL));
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline, 7, &raw, &host));
    host.fireAtTick = 200; raw.map_time = DM1_MAP_TIME_MAKE(1, 200);
    RT_CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(&f.world.timeline, 7, &raw, &host, 1));
    f.world.projectiles.entries[0].scheduledAtTick = 200;
    RT_CHECK(F0890g_ORCH_ValidateF0218ImpactOwner_Compat(&f.world, 0));
    /* Free slot0 is deliberately popped first; allocate and remove a real
     * hurt event so the next live producer has sparse LIFO slot0 again. */
    RT_CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&f.world, 0));
    RT_CHECK(F0734_TIMELINE_NativeRemove_Compat(&f.world.timeline, 0, NULL, NULL));
    memset(&sourceDoor, 0, sizeof(sourceDoor));
    memset(sourceDoorRaw, 0, sizeof(sourceDoorRaw));
    sourceDoor.next = THING_ENDOFLIST; sourceDoor.vertical = 1; sourceDoor.button = 1;
    rt_word(sourceDoorRaw, THING_ENDOFLIST); rt_word(sourceDoorRaw + 2, (1u << 5) | (1u << 6));
    f.things.doors = &sourceDoor;
    f.things.doorCount = f.things.thingCounts[THING_TYPE_DOOR] =
        f.dungeon.header.thingCounts[THING_TYPE_DOOR] = 1;
    f.things.rawThingData[THING_TYPE_DOOR] = sourceDoorRaw;
    f.squares[0][1] = (DUNGEON_ELEMENT_DOOR << 5) | 2;
    RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(
        &f.dungeon, &f.things, 0, THING_ENDOFLIST, 0, 0, 1));
    RT_CHECK(F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon, &f.things, 0, 0, 1) == 0);
    rattleCalls = badSound = preludeCalls = 0;
    memset(&dispatchResult, 0, sizeof(dispatchResult));
    return 1;
}
static struct TimelineEvent_Compat event_for(int type, int effect, unsigned time)
{
    struct TimelineEvent_Compat e;
    memset(&e, 0, sizeof(e));
    e.kind = TIMELINE_EVENT_SQUARE_STATE; e.fireAtTick = time;
    e.mapX = 0; e.mapY = 1; e.aux0 = type; e.aux1 = effect; e.aux4 = 173;
    return e;
}
static int add_with_opaque_cell(const struct TimelineEvent_Compat *e, unsigned char cell,
                                int *physical)
{
    struct DM1_Event_V1 raw;
    struct TimelineEvent_Compat host;
    *physical = f.world.timeline.nativePool.firstUnusedIndex;
    RT_CHECK(F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world, e));
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline, *physical, &raw, &host));
    raw.c_cell = cell;
    RT_CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(&f.world.timeline, *physical, &raw, &host, 0));
    return 1;
}
static int dispatch(unsigned tick)
{
    DM1SourceSoundRuntime_Compat audio;
    DM1RuntimeContext_Compat context;
    memset(&audio, 0, sizeof(audio)); audio.request = observe_rattle;
    context = dispatch_context(&audio);
    if (!set_clock(tick)) return -99;
    memset(&dispatchResult, 0, sizeof(dispatchResult));
    return F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world, &dispatchResult, &context);
}
static int test_actual_c10_animation_final_rattle(void)
{
    int physical;
    struct TimelineEvent_Compat e = event_for(DM1_EVENT_DOOR, DM1_EFFECT_SET, 100), host;
    struct DM1_Event_V1 raw;
    ProjectileOwnerSnapshot projectile;
    RT_CHECK(prepare_dispatch_fixture() && capture_projectile(&projectile));
    RT_CHECK(add_with_opaque_cell(&e, 0xa5, &physical) && physical == 0);
    RT_CHECK(dispatch(100) == 2 && !badSound && rattleCalls == 1);
    RT_CHECK((f.squares[0][1] & 7) == 1 && f.world.timeline.count == 2 &&
             F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline, physical, &raw, &host));
    RT_CHECK(raw.type == DM1_EVENT_DOOR_ANIMATION && raw.priority == 173 &&
             raw.c_cell == 0xa5 && raw.c_effect == DM1_EFFECT_SET &&
             raw.map_time == DM1_MAP_TIME_MAKE(0, 101) &&
             DM1_PC34_DoorSquare_BindingMatches(&raw, &host) &&
             projectile_unchanged(&projectile));
    RT_CHECK(dispatch(101) == 1 && !badSound && rattleCalls == 2 &&
             (f.squares[0][1] & 7) == 0 && f.world.timeline.count == 1 &&
             f.world.timeline.nativePool.firstUnusedIndex == physical &&
             projectile_unchanged(&projectile) && !f.world.pc34NativeTimelineFault);
    return 1;
}
static int test_actual_blocked_toggle_overdue(void)
{
    int physical;
    struct TimelineEvent_Compat e = event_for(DM1_EVENT_FAKEWALL, DM1_EFFECT_TOGGLE, 100), host;
    struct DM1_Event_V1 raw;
    ProjectileOwnerSnapshot projectile;
    RT_CHECK(prepare_dispatch_fixture() && capture_projectile(&projectile));
    RT_CHECK(F0515_DUNGEON_UnlinkThingFromList_Compat(
        &f.dungeon, &f.things, 0, THING_ENDOFLIST, 0, 0, 1));
    f.squares[0][1] = (DUNGEON_ELEMENT_FAKEWALL << 5) | 4;
    f.world.party.mapX = 0; f.world.party.mapY = 1;
    RT_CHECK(add_with_opaque_cell(&e, 0xd7, &physical));
    RT_CHECK(dispatch(103) == 4 && rattleCalls == 0 && !badSound);
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline, physical, &raw, &host));
    RT_CHECK(raw.type == DM1_EVENT_FAKEWALL && raw.priority == 173 &&
             raw.c_cell == 0xd7 && raw.c_effect == DM1_EFFECT_TOGGLE &&
             raw.map_time == DM1_MAP_TIME_MAKE(0, 104) &&
             host.fireAtTick == 104 && host.aux1 == DM1_EFFECT_TOGGLE &&
             (f.squares[0][1] & 4) && projectile_unchanged(&projectile) &&
             !f.world.pc34NativeTimelineFault);
    return 1;
}
static int test_empty_party_still_blocks_closing_door(void)
{
    int physical;
    struct TimelineEvent_Compat e = event_for(DM1_EVENT_DOOR, DM1_EFFECT_CLEAR, 100), host;
    struct DM1_Event_V1 raw;
    struct RngState_Compat rng;
    RT_CHECK(prepare_dispatch_fixture());
    e.kind = TIMELINE_EVENT_DOOR_ANIMATE; e.aux0 = -1;
    f.world.party.championCount = 0;
    f.world.party.mapX = 0; f.world.party.mapY = 1;
    RT_CHECK(add_with_opaque_cell(&e, 0xf3, &physical));
    rng = f.world.masterRng;
    /* Even with no champions, source tests the party location and retries
     * at original Map_Time+2. No damage or obstruction sound is requested. */
    RT_CHECK(dispatch(100) == 1 && rattleCalls == 0 && !badSound &&
             !memcmp(&rng, &f.world.masterRng, sizeof(rng)));
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline, physical, &raw, &host));
    RT_CHECK((f.squares[0][1] & 7) == 2 && raw.type == DM1_EVENT_DOOR_ANIMATION &&
             raw.map_time == DM1_MAP_TIME_MAKE(0, 102) && raw.priority == 173 &&
             raw.c_cell == 0xf3 && raw.c_effect == DM1_EFFECT_CLEAR);
    for (int i = 0; i < dispatchResult.emissionCount; ++i)
        RT_CHECK(dispatchResult.emissions[i].kind != EMIT_DAMAGE_DEALT &&
                 dispatchResult.emissions[i].kind != EMIT_SOUND_REQUEST);
    return 1;
}
static int test_future_corrupt_binding_blocks_phase_before_prelude(void)
{
    static ResidentTpFixture before;
    struct DungeonDoor_Compat doorBefore;
    unsigned char rawBefore[4];
    DM1RuntimeContext_Compat context = dispatch_context(NULL);
    struct TickInput_Compat input;
    for (int corruption = 0; corruption < 5; ++corruption) {
        int physical;
        struct TimelineEvent_Compat e = event_for(DM1_EVENT_DOOR, DM1_EFFECT_SET, 110);
        RT_CHECK(prepare_dispatch_fixture() && add_with_opaque_cell(&e, 0xab, &physical));
        /* Deliberate malformed receipt: source and sidecar must be checked
         * even though T110 has not become due at the current T100 phase. */
        if (corruption == 0) f.world.timeline.events[physical].aux1 = DM1_EFFECT_CLEAR;
        if (corruption == 1) ++f.world.timeline.events[physical].aux4;
        if (corruption == 2) ++f.world.timeline.events[physical].mapY;
        if (corruption == 3) f.world.timeline.events[physical].aux0 = DM1_EVENT_PIT;
        if (corruption == 4) f.world.timeline.events[physical].aux2 = DM1_EVENT_CORRIDOR;
        f.world.pc34M10ProjectileDispatchTick = 100;
        f.world.pc34M10ProjectileDispatchMask = 0;
        before = f; doorBefore = sourceDoor; memcpy(rawBefore, sourceDoorRaw, sizeof(rawBefore));
        memset(&dispatchResult, 0, sizeof(dispatchResult));
        RT_CHECK(F0884_ORCH_EndSourceInputPhaseWithContext_Compat(
            &f.world, &dispatchResult, count_phase_callback, count_phase_callback,
            NULL, &context) == ORCH_FAIL);
        RT_CHECK(preludeCalls == 0 && dispatchResult.emissionCount == 0 &&
                 !memcmp(&before, &f, sizeof(f)) &&
                 !memcmp(&doorBefore, &sourceDoor, sizeof(sourceDoor)) &&
                 !memcmp(rawBefore, sourceDoorRaw, sizeof(rawBefore)));
        memset(&input, 0, sizeof(input));
        input.tick = 100; input.forcedRngAdvance = 5;
        memset(&dispatchResult, 0, sizeof(dispatchResult));
        RT_CHECK(F0884_ORCH_AdvanceOneTick_Compat(&f.world, &input, &dispatchResult) == ORCH_FAIL &&
                 !memcmp(&before, &f, sizeof(f)));
    }
    return 1;
}
static struct RngState_Compat expectedDoorRng;
static unsigned expectedDoorHP;
static unsigned expectedReactionTick;
static int expectedReactionPriority, creatureThuds, creatureSoundBad;
static unsigned expectedCreatureSoundTick;
static int expectedDoorReopenState;

static int find_expected_danger_reaction(void)
{
    int count = 0;
    for (int physical = 0; physical < f.world.timeline.capacity; ++physical) {
        struct DM1_Event_V1 raw;
        struct TimelineEvent_Compat host;
        if (!F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline, physical, &raw, &host)) continue;
        if (raw.type != DM1_EVENT_REACTION_DANGER_ON_SQUARE) continue;
        ++count;
        RT_CHECK(raw.map_time == DM1_MAP_TIME_MAKE(0, expectedReactionTick) &&
                 raw.priority == expectedReactionPriority && raw.b_mapX == 0 && raw.b_mapY == 1 &&
                 raw.c_cell == 0 && raw.c_effect == 0 &&
                 host.kind == TIMELINE_EVENT_CREATURE_REACTION && host.aux0 == 0 &&
                 host.aux1 == f.groups[0].creatureType && host.aux3 == 0 &&
                 (host.aux4 & TIMELINE_AUX4_SOURCE_PRIORITY_VALID));
    }
    RT_CHECK(count == 1);
    return 1;
}
static int observe_creature_thud(void *owner, struct GameWorld_Compat *world,
                                const DM1SourceSoundRequest_Compat *request)
{
    (void)owner;
    ++creatureThuds;
    /* F0191 and source CM3 precede reopening, which in turn precedes the
     * mode1 thud. At this boundary the C01 retry has not been inserted yet. */
    if (!request || world != &f.world || request->soundIndex != DM1_SND_WOODEN_THUD ||
        request->mode != 1 || request->sourceMapIndex != 0 ||
        request->sourceX != 0 || request->sourceY != 1 || request->gameTick != expectedCreatureSoundTick ||
        (f.squares[0][1] & 7) != expectedDoorReopenState || f.groups[0].health[0] != expectedDoorHP ||
        rt_read(f.rawGroups + 6) != expectedDoorHP ||
        memcmp(&f.world.masterRng, &expectedDoorRng, sizeof(expectedDoorRng)) ||
        !find_expected_danger_reaction()) creatureSoundBad = 1;
    return !creatureSoundBad;
}
static int test_actual_surviving_group_obstruction(void)
{
    DM1_F0267GroupPhysicalRequestPc34 move;
    struct DM1CreatureInfo_Compat info;
    struct DM1ActiveGroup_Compat history;
    struct TimelineEvent_Compat e, host;
    struct DM1_Event_V1 raw;
    DM1SourceSoundRuntime_Compat audio;
    DM1RuntimeContext_Compat context;
    ProjectileOwnerSnapshot projectile;
    int physical, sourceReturn = -1;
    RT_CHECK(prepare_dispatch_fixture());
    /* A horizontal door has source threshold1 regardless of creature
     * height. Enter only while OPEN through the actual F0267 owner. */
    sourceDoor.vertical = 0; rt_word(sourceDoorRaw + 2, 1u << 6);
    f.squares[0][1] = (f.squares[0][1] & ~7u);
    RT_CHECK(F0890d_ORCH_GetCreatureInfoForWorld_Compat(&f.world, f.groups[0].creatureType, &info) &&
             !(info.attributes & 0x0040) && f.groups[0].count == 0 && f.groups[0].health[0] == 100);
    memset(&move, 0, sizeof(move));
    move.groupThing = THING_TYPE_GROUP << 10;
    move.sourceMapX = move.sourceMapY = 1;
    move.destinationMapX = 0; move.destinationMapY = 1;
    memset(&dispatchResult, 0, sizeof(dispatchResult));
    RT_CHECK(F0267_DM1_GROUP_MovePhysicalWithContext_Compat(
        &f.world, &move, &dispatchResult, NULL, &sourceReturn) && sourceReturn == 0 &&
        rt_group_owners(&f, 0, 0, 1) == 1 && rt_group_owners(&f, 0, 1, 1) == 0 &&
        rt_ai_owners(&f) == 1 && rt_read(f.rawGroups) == f.groups[0].next);
    RT_CHECK(capture_projectile(&projectile));
    e = event_for(DM1_EVENT_DOOR, DM1_EFFECT_CLEAR, 100);
    e.kind = TIMELINE_EVENT_DOOR_ANIMATE; e.aux0 = -1;
    RT_CHECK(add_with_opaque_cell(&e, 0x93, &physical));
    RT_CHECK(dispatch(100) == 1 && rattleCalls == 1 && !badSound &&
             (f.squares[0][1] & 7) == 1 && f.groups[0].health[0] == 100);
    RT_CHECK(set_clock(101));
    expectedDoorRng = f.world.masterRng;
    /* GROUP.C F0191: attack5 => base4 + M005_RANDOM(2), one survivor. */
    expectedDoorHP = 100u - (unsigned)(4 + F0732_COMBAT_RngRandom_Compat(&expectedDoorRng, 2));
    memset(&history, 0, sizeof(history));
    RT_CHECK(F0209_DM1_GROUP_ReadHistory_Compat(&f.world, 0, &history));
    {
        int movement = info.movementTicks == 255 ? 100 : info.movementTicks;
        int elapsed = (unsigned char)((unsigned char)101 - (unsigned char)history.lastMoveTime);
        int delay = ((movement + 2) >> 2) - elapsed;
        if (delay < 1) delay = 1;
        expectedReactionTick = 101u + (unsigned)delay;
        expectedReactionPriority = 255 - info.movementTicks;
    }
    creatureThuds = creatureSoundBad = 0;
    expectedCreatureSoundTick = 101; expectedDoorReopenState = 0;
    memset(&audio, 0, sizeof(audio)); audio.request = observe_creature_thud;
    context = dispatch_context(&audio);
    memset(&dispatchResult, 0, sizeof(dispatchResult));
    RT_CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(
        &f.world, &dispatchResult, &context) == 1 && creatureThuds == 1 && !creatureSoundBad);
    RT_CHECK(f.groups[0].health[0] == expectedDoorHP && rt_read(f.rawGroups + 6) == expectedDoorHP &&
             !memcmp(&f.world.masterRng, &expectedDoorRng, sizeof(expectedDoorRng)) &&
             find_expected_danger_reaction() && projectile_unchanged(&projectile));
    /* C29 is inserted first and takes the just-popped slot. C01 then takes
     * another physical free row; neither may change the unrelated C14. */
    {
        int found = 0;
        for (int slot = 0; slot < f.world.timeline.capacity; ++slot) {
            if (!F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline, slot, &raw, &host) ||
                raw.type != DM1_EVENT_DOOR_ANIMATION) continue;
            ++found;
            RT_CHECK(raw.map_time == DM1_MAP_TIME_MAKE(0, 103) && raw.priority == 173 &&
                     raw.c_cell == 0x93 && raw.c_effect == DM1_EFFECT_CLEAR &&
                     slot != physical && DM1_PC34_DoorSquare_BindingMatches(&raw, &host));
        }
        RT_CHECK(found == 1 && !f.world.pc34NativeTimelineFault);
    }
    return 1;
}

static int test_actual_c10_noop_guards(void)
{
    const int states[] = { 5, 0, 4 };
    const int effects[] = { DM1_EFFECT_SET, DM1_EFFECT_SET, DM1_EFFECT_CLEAR };
    for (unsigned i = 0; i < sizeof(states)/sizeof(states[0]); ++i) {
        int physical;
        struct RngState_Compat rng;
        ProjectileOwnerSnapshot projectile;
        struct TimelineEvent_Compat e = event_for(DM1_EVENT_DOOR, effects[i], 100);
        RT_CHECK(prepare_dispatch_fixture() && capture_projectile(&projectile));
        f.squares[0][1] = (f.squares[0][1] & ~7u) | states[i];
        RT_CHECK(add_with_opaque_cell(&e, 0xe9, &physical));
        rng = f.world.masterRng;
        RT_CHECK(dispatch(100) == 1 && !rattleCalls && !badSound &&
                 (f.squares[0][1] & 7) == states[i] && f.world.timeline.count == 1 &&
                 f.world.timeline.nativePool.firstUnusedIndex == physical &&
                 !f.world.pc34NativeTimelineFault && projectile_unchanged(&projectile) &&
                 !memcmp(&rng, &f.world.masterRng, sizeof(rng)));
        for (int emission = 0; emission < dispatchResult.emissionCount; ++emission)
            RT_CHECK(dispatchResult.emissions[emission].kind != EMIT_SOUND_REQUEST &&
                     dispatchResult.emissions[emission].kind != EMIT_DOOR_STATE);
    }
    return 1;
}
static int test_c00_vertical_independent_of_square_ns(void)
{
    for (int vertical = 0; vertical <= 1; ++vertical) for (int ns = 0; ns <= 1; ++ns) {
        DM1_F0267GroupPhysicalRequestPc34 move;
        struct DM1CreatureInfo_Compat info;
        struct DM1ActiveGroup_Compat history;
        struct TimelineEvent_Compat e, host;
        struct DM1_Event_V1 raw;
        ProjectileOwnerSnapshot projectile;
        DM1SourceSoundRuntime_Compat audio;
        DM1RuntimeContext_Compat context;
        int physical, sourceReturn = -1;
        unsigned due = vertical ? 102u : 101u;
        RT_CHECK(prepare_dispatch_fixture());
        /* Source Rockpile attributes0x0300 have Height2 and are material.
         * This fixture seed precedes the genuine ACTIVE/SFT F0267 move. */
        f.groups[0].creatureType = DM1_CREATURE_TYPE_ROCKPILE;
        f.world.creatureAI[0].creatureType = DM1_CREATURE_TYPE_ROCKPILE;
        f.maps[0].allowedCreatureTypes[0] = DM1_CREATURE_TYPE_ROCKPILE;
        rt_group_raw_active(&f, 0);
        RT_CHECK(F0890d_ORCH_GetCreatureInfoForWorld_Compat(&f.world, f.groups[0].creatureType, &info) &&
                 !(info.attributes & 0x0040) && ((info.attributes >> 7) & 3) == 2);
        sourceDoor.vertical = vertical;
        rt_word(sourceDoorRaw + 2, ((unsigned)vertical << 5) | (1u << 6));
        f.squares[0][1] = (DUNGEON_ELEMENT_DOOR << 5) |
            DUNGEON_SQUARE_MASK_THING_LIST | ((unsigned)ns << 3);
        memset(&move, 0, sizeof(move));
        move.groupThing = THING_TYPE_GROUP << 10;
        move.sourceMapX = move.sourceMapY = 1;
        move.destinationMapX = 0; move.destinationMapY = 1;
        memset(&dispatchResult, 0, sizeof(dispatchResult));
        RT_CHECK(F0267_DM1_GROUP_MovePhysicalWithContext_Compat(
            &f.world, &move, &dispatchResult, NULL, &sourceReturn) && sourceReturn == 0 &&
            rt_group_owners(&f, 0, 0, 1) == 1 && rt_ai_owners(&f) == 1);
        RT_CHECK(capture_projectile(&projectile));
        e = event_for(DM1_EVENT_DOOR, DM1_EFFECT_CLEAR, 100);
        e.kind = TIMELINE_EVENT_DOOR_ANIMATE; e.aux0 = -1;
        RT_CHECK(add_with_opaque_cell(&e, 0xbc, &physical));
        RT_CHECK(dispatch(100) == 1 && (f.squares[0][1] & 7) == 1 && rattleCalls == 1 && !badSound);
        if (vertical) {
            RT_CHECK(dispatch(101) == 1 && (f.squares[0][1] & 7) == 2 &&
                     f.groups[0].health[0] == 100 && rattleCalls == 2 && !badSound);
        }
        RT_CHECK(set_clock(due));
        expectedDoorRng = f.world.masterRng;
        expectedDoorHP = 100u - (unsigned)(4 + F0732_COMBAT_RngRandom_Compat(&expectedDoorRng, 2));
        memset(&history, 0, sizeof(history));
        RT_CHECK(F0209_DM1_GROUP_ReadHistory_Compat(&f.world, 0, &history));
        {
            int movement = info.movementTicks == 255 ? 100 : info.movementTicks;
            int elapsed = (unsigned char)((unsigned char)due - (unsigned char)history.lastMoveTime);
            int delay = ((movement + 2) >> 2) - elapsed;
            if (delay < 1) delay = 1;
            expectedReactionTick = due + (unsigned)delay;
            expectedReactionPriority = 255 - info.movementTicks;
        }
        expectedCreatureSoundTick = due;
        expectedDoorReopenState = vertical ? 1 : 0;
        creatureThuds = creatureSoundBad = 0;
        memset(&audio, 0, sizeof(audio)); audio.request = observe_creature_thud;
        context = dispatch_context(&audio);
        memset(&dispatchResult, 0, sizeof(dispatchResult));
        RT_CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(
            &f.world, &dispatchResult, &context) == 1 && creatureThuds == 1 && !creatureSoundBad &&
            f.groups[0].health[0] == expectedDoorHP && projectile_unchanged(&projectile));
        {
            int found = 0;
            for (int slot = 0; slot < f.world.timeline.capacity; ++slot) {
                if (!F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline, slot, &raw, &host) ||
                    raw.type != DM1_EVENT_DOOR_ANIMATION) continue;
                ++found;
                RT_CHECK(raw.map_time == DM1_MAP_TIME_MAKE(0, due + 2) &&
                         raw.priority == 173 && raw.c_cell == 0xbc &&
                         raw.c_effect == DM1_EFFECT_CLEAR &&
                         (f.squares[0][1] & 8) == ((unsigned)ns << 3));
            }
            RT_CHECK(found == 1 && !f.world.pc34NativeTimelineFault);
        }
    }
    return 1;
}

int main(void)
{
    if (!test_actual_c10_noop_guards() ||
        !test_c00_vertical_independent_of_square_ns() ||
        !test_actual_surviving_group_obstruction() ||
        !test_actual_c10_animation_final_rattle() ||
        !test_actual_blocked_toggle_overdue() ||
        !test_empty_party_still_blocks_closing_door() ||
        !test_future_corrupt_binding_blocks_phase_before_prelude()) return 1;
    puts("PASS native door/square actual dispatch, source continuations and phase admission");
    return 0;
}
