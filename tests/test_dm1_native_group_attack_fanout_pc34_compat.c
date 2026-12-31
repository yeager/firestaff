/* Actual native C37 dispatch into GROUP.C F0209's descending attack fanout.
 * Uses public source components as the independent RNG/event-plan oracle;
 * no source EVENT or in-flight ownership receipt is injected into dispatch.
 * Constructed source fixture, not original-media campaign evidence.
 */
#define main unused_native_group_continuation_main
#include "test_dm1_native_group_continuation_pc34_compat.c"
#undef main
#include "dm1_v1_group_active_state_pc34_compat.h"

static int prepare_visible_two_creature_bootstrap(ProjectileOwnerSnapshot *projectile)
{
    struct TickResult_Compat result;
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    RT_CHECK(rt_init(&f, 0));
    f.groups[0].creatureType = CREATURE_TYPE_TROLIN;
    f.groups[0].count = 1; /* Two creatures, occupying cells0 and1. */
    f.groups[0].cells = 0 | (1 << 2);
    f.groups[0].health[1] = 100;
    f.groups[0].direction = 0;
    rt_group_raw(&f, 0);
    f.maps[0].allowedCreatureTypes[0] = CREATURE_TYPE_TROLIN;
    f.world.party.mapX = 1;
    f.world.party.mapY = 0;
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline, 100, 8));
    memset(&result, 0, sizeof(result));
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(
        &f.world, &result) == 1);
    RT_CHECK(source_c37_at(0) && f.world.creatureAICount == 1 &&
             f.world.pc34ActiveGroupDirections[0] == 0);
    for (int filler = 0; filler < 3; ++filler)
        RT_CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&f.world, 0));
    RT_CHECK(launch_actual_projectile());
    RT_CHECK(f.c14.eventIndex == 4);
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
        &f.world.timeline, 4, &source, &payload));
    /* Keep this genuine unrelated C49 pending beyond the attack fanout.
     * The fixture explicitly reschedules its clock, not its physical slot. */
    source.map_time = DM1_MAP_TIME_MAKE(1, 110);
    payload.fireAtTick = 110;
    RT_CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(
        &f.world.timeline, 4, &source, &payload, 1));
    f.world.projectiles.entries[0].scheduledAtTick = 110;
    RT_CHECK(capture_projectile(projectile));

    RT_CHECK(F0734_TIMELINE_NativeRemove_Compat(&f.world.timeline, 2, NULL, NULL));
    RT_CHECK(F0734_TIMELINE_NativeRemove_Compat(&f.world.timeline, 3, NULL, NULL));
    RT_CHECK(F0734_TIMELINE_NativeRemove_Compat(&f.world.timeline, 1, NULL, NULL));
    RT_CHECK(f.world.timeline.count == 2 &&
             f.world.timeline.nativePool.firstUnusedIndex == 1 &&
             f.world.timeline.nativePool.pc34FreeNext[1] == 3 &&
             f.world.timeline.nativePool.pc34FreeNext[3] == 2 &&
             projectile_unchanged(projectile));
    RT_CHECK(F0724_TIMELINE_Tick_Compat(&f.world.timeline, 1));
    f.world.gameTick = 101;
    return 1;
}

static int plan_source_attack_fanout(struct DM1GroupAddEventPlan_Compat plans[2],
                                    struct DM1ActiveGroup_Compat *active,
                                    struct RngState_Compat *rng,
                                    struct DM1CreatureInfo_Compat *info)
{
    struct DM1GroupBehaviorContext_Compat context;
    struct DM1BehaviorResult_Compat behavior;
    static struct GameWorld_Compat visibilityWorld;
    const struct CreatureAIState_Compat *ai = &f.world.creatureAI[0];
    memset(&context, 0, sizeof(context));
    memset(active, 0, sizeof(*active));
    memset(&behavior, 0, sizeof(behavior));
    memcpy(rng, &f.world.masterRng, sizeof(*rng));
    RT_CHECK(F0890d_ORCH_GetCreatureInfoForWorld_Compat(
        &f.world, CREATURE_TYPE_TROLIN, info));
    context.currentGroupMapX = context.currentGroupMapY = 1;
    context.partyMapX = 1;
    context.partyMapY = 0;
    context.currentMapIndex = context.partyMapIndex = 0;
    context.partyChampionCount = 1;
    context.creatureType = CREATURE_TYPE_TROLIN;
    context.groupBehavior = DM1_BEHAVIOR_WANDER;
    context.creatureCount = 1;
    context.creatureInfo = *info;
    context.creatureSize = info->attributes & DM1_ATTR_SIZE_MASK;
    context.movementTicks = info->movementTicks;
    context.currentGroupDistanceToParty = 1;
    context.currentTickLow = 101;
    context.eventType = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    RT_CHECK(F0228_DM1_GROUP_GetDirectionsWhereDestinationIsVisibleFromSource_Compat(
        1, 1, 1, 0, rng, &context.currentGroupPrimaryDirToParty,
        &context.currentGroupSecondaryDirToParty));
    RT_CHECK(context.currentGroupPrimaryDirToParty == 0);

    active->groupThingIndex = 0;
    active->cells = f.groups[0].cells;
    active->directions = f.world.pc34ActiveGroupDirections[0];
    active->delayFleeingFromTarget = ai->fearCounter & 0xff;
    active->targetMapX = ai->lastSeenPartyMapX;
    active->targetMapY = ai->lastSeenPartyMapY;
    active->priorMapX = ai->groupMapX;
    active->priorMapY = ai->groupMapY;
    active->lastMoveTime = ai->lastSeenPartyTick;
    active->homeMapX = f.world.pc34ActiveGroupHomeMapX[0];
    active->homeMapY = f.world.pc34ActiveGroupHomeMapY[0];
    for (int i = 0; i < 4; ++i) active->aspect[i] = ai->aspect[i];
    RT_CHECK(F0209_DM1_GROUP_ReadHistory_Compat(&f.world, 0, active));
    /* F0200's real loaded-square visibility route owns any visibility RNG.
     * Use a world copy so the oracle cannot advance the dispatched world. */
    memcpy(&visibilityWorld, &f.world, sizeof(visibilityWorld));
    memcpy(&visibilityWorld.masterRng, rng, sizeof(*rng));
    context.distanceToVisibleParty = F0890f_ORCH_GetActiveGroupVisibleDistance_Compat(
        &visibilityWorld, &context, active);
    memcpy(rng, &visibilityWorld.masterRng, sizeof(*rng));
    RT_CHECK(context.distanceToVisibleParty == 1);
    RT_CHECK(F0810_DM1_GROUP_DispatchBehavior_Compat(&context, active, rng, &behavior));
    RT_CHECK(behavior.newBehavior == DM1_BEHAVIOR_ATTACK &&
             behavior.actionKind == DM1_ACTION_ATTACK);

    /* GROUP.C F0209:2103-2127 visits the highest creature first. Both
     * already face north, so there is no F0205 turn or turn-delay draw.
     * A C37 entry also does not add incoming C.Ticks to these first attacks. */
    for (int creature = 1; creature >= 0; --creature) {
        DM1_V1_F0179_CreatureAspectUpdateReceipt_PC34 aspect;
        RT_CHECK(((active->directions >> (creature * 2)) & 3) == 0);
        RT_CHECK(F0179_DM1_GROUP_GetCreatureAspectUpdateTime_Compat(
            active, &f.groups[0], info, creature, 0, 101, rng, &aspect));
        RT_CHECK(aspect.valid && F0208_DM1_GROUP_BuildAddEventPlan_Compat(
            DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0 + creature, 102,
            aspect.next_update_time, &plans[creature]));
        RT_CHECK(plans[creature].valid && plans[creature].mapTime > 101 &&
                 plans[creature].eventType >= DM1_EVENT_UPDATE_ASPECT_CREATURE_0 &&
                 plans[creature].eventType <= DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3);
    }
    return 1;
}

static int run_actual_native_attack_fanout(void)
{
    ProjectileOwnerSnapshot projectile;
    struct DM1GroupAddEventPlan_Compat plans[2];
    struct DM1ActiveGroup_Compat active;
    struct DM1CreatureInfo_Compat info;
    struct RngState_Compat rng;
    struct DM1_EventQueue_V1 expectedPool;
    struct DM1_Event_V1 popped, source, expected;
    struct TimelineEvent_Compat payload;
    struct TickResult_Compat result;
    DM1RuntimeContext_Compat context;
    int physicalForCreature[2] = {-1, -1};
    RT_CHECK(prepare_visible_two_creature_bootstrap(&projectile));
    RT_CHECK(plan_source_attack_fanout(plans, &active, &rng, &info));
    memcpy(&expectedPool, &f.world.timeline.nativePool, sizeof(expectedPool));
    RT_CHECK(dm1v1_event_extract_first(&expectedPool, &popped) &&
             popped.type == DM1_EVENT_UPDATE_BEHAVIOR_GROUP);
    for (int creature = 1; creature >= 0; --creature) {
        memset(&expected, 0, sizeof(expected));
        expected.map_time = DM1_MAP_TIME_MAKE(0, plans[creature].mapTime);
        expected.type = (unsigned char)plans[creature].eventType;
        expected.priority = (unsigned char)(255 - info.movementTicks);
        expected.b_mapX = expected.b_mapY = 1;
        expected.c_cell = (unsigned char)plans[creature].ticks;
        expected.c_effect = (unsigned char)(plans[creature].ticks >> 8);
        physicalForCreature[creature] = dm1v1_event_add(&expectedPool, &expected);
    }
    RT_CHECK(physicalForCreature[1] == 0 && physicalForCreature[0] == 1);
    memset(&context, 0, sizeof(context));
    context.projectileSourceProfileBound = 1;
    context.projectileSourceProfile = DM1_F0216_SOURCE_PC34;
    memset(&result, 0, sizeof(result));
    RT_CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(
        &f.world, &result, &context) == 1);
    RT_CHECK(f.world.timeline.count == 3 &&
             f.groups[0].behavior == DM1_BEHAVIOR_ATTACK &&
             f.world.creatureAI[0].stateKind == AI_STATE_ATTACK &&
             !memcmp(&f.world.masterRng, &rng, sizeof(rng)) &&
             projectile_unchanged(&projectile));
    for (int creature = 0; creature < 2; ++creature) {
        int physical = physicalForCreature[creature];
        RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
            &f.world.timeline, physical, &source, &payload));
        RT_CHECK(source_event_equal(&source, &expectedPool.events[physical]) &&
                 payload.kind == TIMELINE_EVENT_CREATURE_REACTION &&
                 payload.fireAtTick == plans[creature].mapTime &&
                 payload.mapIndex == 0 && payload.mapX == 1 && payload.mapY == 1 &&
                 payload.aux0 == 0 && payload.aux1 == CREATURE_TYPE_TROLIN &&
                 payload.aux2 == plans[creature].eventType &&
                 payload.aux3 == (int)plans[creature].ticks &&
                 payload.aux4 == (0x100 | TIMELINE_AUX4_SOURCE_PRIORITY_VALID |
                                  (255 - info.movementTicks)));
    }
    for (int creature = 0; creature < 4; ++creature)
        RT_CHECK(f.world.creatureAI[0].aspect[creature] == active.aspect[creature]);
    RT_CHECK(f.world.timeline.nativePool.firstUnusedIndex == expectedPool.firstUnusedIndex &&
             f.world.timeline.nativePool.eventCount == expectedPool.eventCount &&
             !memcmp(f.world.timeline.nativePool.pc34FreeNext, expectedPool.pc34FreeNext,
                     sizeof(expectedPool.pc34FreeNext)) &&
             !memcmp(f.world.timeline.nativePool.timeline, expectedPool.timeline,
                     (size_t)expectedPool.eventCount * sizeof(expectedPool.timeline[0])) &&
             f.world.pc34CurrentProjectileEvent.phase == DM1_CURRENT_PROJECTILE_EVENT_NONE &&
             !f.world.pc34NativeTimelineFault);
    puts("PASS actual native C37 descending two-creature source fanout and RNG");
    return 1;
}



#ifndef FIRESTAFF_NATIVE_ATTACK_FANOUT_FIXTURE_ONLY
/* AdvanceOneTick is ApplySourceFrameCommand + EndSourceInputPhase with
 * zero forced-RNG input. Use the same owners for this explicit bound-policy
 * CMD_NONE case, passing the borrowed context only to the actual End phase. */
static int actual_c38_source_phase(struct GameWorld_Compat *world,
    const struct TickInput_Compat *input, struct TickResult_Compat *result,
    const DM1RuntimeContext_Compat *context)
{
    int rc;
    if (!context) return F0884_ORCH_AdvanceOneTick_Compat(world, input, result);
    if (input->command != CMD_NONE || input->forcedRngAdvance != 0) return ORCH_FAIL;
    memset(result, 0, sizeof(*result));
    result->preTick = world->gameTick; /* Diagnostic result, not a World store. */
    rc = F0884_ORCH_ApplySourceFrameCommand_Compat(world, input, result);
    if (rc != ORCH_OK) return rc;
    return F0884_ORCH_EndSourceInputPhaseWithContext_Compat(
        world, result, NULL, NULL, NULL, context);
}

/* GROUP.C F0183/F0195 owns raw byte5 as an ACTIVE slot, independently
 * of the centered formation255. F0209/F0208 produce C38 themselves.
 * PROJEXPL.C F0230:1340-1347 wakes a living target before parry/hit RNG;
 * GROUP.C F0207 updates the attack marker even when F0286 finds no target.
 * Fixed pre-admission input only: no post-admission queue, clock or RNG edits.
 */
static int actual_centered_skeleton_rest_attack_with_policy(int livingTarget, int programBound)
{
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    DM1RuntimeEventReceipt_Compat receipts[16];
    DM1RuntimeContext_Compat context = {0}; /* Recompile with the explicit56 ABI. */
    const DM1RuntimeContext_Compat *phaseContext = programBound ? &context : NULL;
    uint64_t cursor, dropped = 0;
    uint32_t previousAttack;
    size_t count;
    int physical = -1, foundC38 = 0, attacks = 0;

    RT_CHECK(rt_init(&f, 0));
    f.groups[0].creatureType = CREATURE_TYPE_SKELETON;
    f.groups[0].count = 0;
    f.groups[0].cells = 255;
    f.groups[0].direction = DIR_NORTH;
    f.maps[0].allowedCreatureTypes[0] = CREATURE_TYPE_SKELETON;
    rt_group_raw(&f, 0); /* Declared source fixture, BEFORE F0195. */
    f.world.party.mapX = 1;
    f.world.party.mapY = 0;
    f.world.party.championCount = livingTarget ? 1 : 0;
    for (int i = 0; i < CHAMPION_MAX_PARTY; ++i)
        F0600_CHAMPION_InitEmpty_Compat(&f.world.party.champions[i]);
    if (livingTarget) {
        struct ChampionState_Compat *champion = &f.world.party.champions[0];
        champion->present = 1;
        champion->hp.current = champion->hp.maximum = 200;
        champion->stamina.current = champion->stamina.maximum = 400;
        champion->food = champion->water = 1500;
        for (int i = 0; i < CHAMPION_ATTR_COUNT; ++i)
            champion->attributes[i] = champion->attributeMaximums[i] = 30;
    }
    RT_CHECK(F0859_LIFECYCLE_Init_Compat(&f.world.lifecycle, &f.world.party));
    f.world.partyIsResting = f.world.lifecycle.rest.isResting = 1;
    f.world.masterRng.seed = 2;
    if (programBound) {
        RT_CHECK(programBound == 1 && livingTarget);
        context.leaderHandThing = THING_NONE;
        context.f0230I34EProgramAdmitted = 1;
        f.world.pc34F0306FirstOperandFirst = 0; /* Declared I34E policy, pre-admission. */
    }
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline, 100, 8));
    memset(&result, 0, sizeof(result));
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(
        &f.world, &result) == 1);
    RT_CHECK(source_c37_at(0) && f.world.creatureAICount == 1 &&
             f.world.pc34ActiveGroupSourceSlotValid[0] &&
             f.world.pc34ActiveGroupSourceSlot[0] == 0 &&
             f.rawGroups[5] == 0 && f.groups[0].cells == 255 &&
             f.world.creatureAI[0].groupCells == 255);
    memset(&input, 0, sizeof(input));
    input.command = CMD_NONE;
    for (int tick = 0; tick < 2; ++tick)
        RT_CHECK(actual_c38_source_phase(&f.world, &input, &result, phaseContext) == ORCH_OK);
    RT_CHECK(f.world.gameTick == 102 && !f.world.pc34NativeTimelineFault);
    for (int first = 0; F0732_TIMELINE_NativeNextSlot_Compat(
             &f.world.timeline, first, &physical, &source, &payload);
         first = physical + 1) {
        if (source.type != DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0) continue;
        RT_CHECK(source.map_time == DM1_MAP_TIME_MAKE(0, 102) &&
                 source.b_mapX == 1 && source.b_mapY == 1 &&
                 payload.kind == TIMELINE_EVENT_CREATURE_REACTION &&
                 payload.aux0 == 0 && payload.aux1 == CREATURE_TYPE_SKELETON);
        ++foundC38;
    }
    RT_CHECK(foundC38 == 1);
    cursor = f.world.dm1RuntimeEventSequence;
    previousAttack = f.world.lifecycle.lastCreatureAttackTime;
    RT_CHECK(actual_c38_source_phase(&f.world, &input, &result, phaseContext) == ORCH_OK);
    RT_CHECK(f.world.gameTick == 103 && !f.world.pc34NativeTimelineFault &&
             f.world.lifecycle.lastCreatureAttackTime == 102 && previousAttack != 102);
    count = DM1_RuntimeEventReceiptsSince_Compat(&f.world, &cursor, receipts, 16, &dropped);
    RT_CHECK(!dropped && count < 16);
    for (size_t i = 0; i < count; ++i) {
        const DM1RuntimeEventReceipt_Compat *receipt = &receipts[i];
        if (receipt->kind != DM1_RUNTIME_EVENT_CREATURE_ATTACK) continue;
        RT_CHECK(livingTarget && receipt->gameTick == 102 && receipt->groupIndex == 0 &&
                 receipt->creatureIndex == 0 && receipt->creatureType == CREATURE_TYPE_SKELETON &&
                 receipt->championIndex == 0 && receipt->fromX == 1 && receipt->fromY == 1 &&
                 receipt->toX == 1 && receipt->toY == 0 && receipt->hpBefore == 200 &&
                 receipt->hpAfter == -1 && receipt->damage >= 0 &&
                 f.world.party.champions[0].hp.current == 200 - receipt->damage);
        ++attacks;
    }
    RT_CHECK(attacks == (livingTarget ? 1 : 0));
    RT_CHECK(f.world.partyIsResting == !livingTarget &&
             f.world.lifecycle.rest.isResting == !livingTarget &&
             rt_group_owners(&f, 0, 1, 1) == 1 && rt_ai_owners(&f) == 1 &&
             f.world.pc34ActiveGroupSourceSlotValid[0] &&
             f.rawGroups[5] == f.world.pc34ActiveGroupSourceSlot[0] &&
             f.groups[0].cells == 255 && f.world.creatureAI[0].groupCells == 255);
    puts(programBound ? "PASS I34E-bound native C38 actual living REST wake and attack receipt" :
         livingTarget ? "PASS native admitted centered Skeleton C38 living REST wake receipt" :
                        "PASS native admitted centered Skeleton C38 empty target preserves REST");
    return 1;
}

/* The three existing cases retain their original unbound execution path. */
static int actual_centered_skeleton_rest_attack(int livingTarget)
{
    return actual_centered_skeleton_rest_attack_with_policy(livingTarget, 0);
}

/* CLIKMENU.C F0366:312-313 calls F0209(CM1) on the blocked
 * square. Exercise the resident source owner rather than injecting a C31.
 */
static int test_party_bump_schedules_native_reaction(void)
{
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    struct RngState_Compat rng;
    RT_CHECK(prepare_native_bootstrap(8));
    f.world.party.mapX = 1;
    f.world.party.mapY = 0;
    memcpy(&rng, &f.world.masterRng, sizeof(rng));
    RT_CHECK(!F0209G_WORLD_SchedulePartyAdjacent_Compat(&f.world, 0, 0, 0));
    RT_CHECK(f.world.timeline.count == 1);
    RT_CHECK(F0209G_WORLD_SchedulePartyAdjacent_Compat(&f.world, 0, 1, 1));
    RT_CHECK(f.world.timeline.count == 2 &&
             !memcmp(&rng, &f.world.masterRng, sizeof(rng)));
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
        &f.world.timeline, 1, &source, &payload));
    RT_CHECK(source.type == DM1_EVENT_UPDATE_ASPECT_GROUP +
                           DM1_CM1_REACTION_PARTY_IS_ADJACENT &&
             source.map_time == DM1_MAP_TIME_MAKE(0, 101) &&
             source.b_mapX == 1 && source.b_mapY == 1 &&
             payload.aux0 == 0 && payload.aux2 == source.type);
    f.world.freezeLifeTicks = 1;
    RT_CHECK(F0209G_WORLD_SchedulePartyAdjacent_Compat(&f.world, 0, 1, 1));
    RT_CHECK(f.world.timeline.count == 2 &&
             !memcmp(&rng, &f.world.masterRng, sizeof(rng)));
    puts("PASS native party bump schedules C31 without RNG; frozen group remains idle");
    return 1;
}

/* A missile can kill a member of an attacking group during that member's own
 * event. F0190 has then already cleaned the queue when F0209 adds the member's
 * next event, which names a creature that is gone. Time must go on, and the
 * event must die out. Found in Theron's Quest, dungeon 2, level 7. */
static int dead_member_events_die_out(void)
{
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    struct TickResult_Compat result;
    DM1RuntimeContext_Compat context;
    int animated = 0, left = 0;
    RT_CHECK(run_actual_native_attack_fanout());
    f.groups[0].count = 0;
    rt_group_raw(&f, 0);
    /* The fanout put creature 1 in slot 0; let its aspect be due first. */
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
        &f.world.timeline, 0, &source, &payload));
    RT_CHECK(source.type == DM1_EVENT_UPDATE_ASPECT_CREATURE_1 ||
             source.type == DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1);
    source.type = DM1_EVENT_UPDATE_ASPECT_CREATURE_1;
    source.c_cell = 1;
    source.c_effect = 0;
    payload.aux2 = source.type;
    payload.aux3 = 1;
    RT_CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(
        &f.world.timeline, 0, &source, &payload, 1));
    memset(&context, 0, sizeof(context));
    context.projectileSourceProfileBound = 1;
    context.projectileSourceProfile = DM1_F0216_SOURCE_PC34;
    for (uint32_t tick = 102; tick < 110; ++tick) {
        int physical = -1;
        RT_CHECK(F0724_TIMELINE_Tick_Compat(&f.world.timeline, 1));
        f.world.gameTick = tick;
        left = 0;
        for (int first = 0; F0732_TIMELINE_NativeNextSlot_Compat(
                 &f.world.timeline, first, &physical, &source, &payload);
             first = physical + 1) {
            if (source.type != DM1_EVENT_UPDATE_ASPECT_CREATURE_1 &&
                source.type != DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1) continue;
            ++left;
            if (source.type == DM1_EVENT_UPDATE_ASPECT_CREATURE_1 &&
                source.map_time == DM1_MAP_TIME_MAKE(0, tick)) ++animated;
        }
        memset(&result, 0, sizeof(result));
        (void)F0887_ORCH_DispatchTimelineEventsWithContext_Compat(
            &f.world, &result, &context);
        RT_CHECK(!f.world.pc34NativeTimelineFault);
    }
    printf("dead member: %d aspect events, %d events left\n", animated, left);
    RT_CHECK(animated == 1 && left == 0);
    puts("PASS events of a killed group member die out without a fault");
    return 1;
}

int main(void)
{
    return test_party_bump_schedules_native_reaction() &&
           run_actual_native_attack_fanout() &&
           dead_member_events_die_out() &&
           actual_centered_skeleton_rest_attack(1) &&
           actual_centered_skeleton_rest_attack(0) &&
           actual_centered_skeleton_rest_attack_with_policy(1, 1) ? 0 : 1;
}
#endif
