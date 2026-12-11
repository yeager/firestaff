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
int main(void)
{
    return run_actual_native_attack_fanout() ? 0 : 1;
}
#endif
