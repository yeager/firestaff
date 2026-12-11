/* Source-shaped fixture: actual F0267/F0180 owners, then actual C01/F0191
 * death. GROUP.C F0189:759-766, F0181:360-366, F0190:861-879.
 * Synthetic runtime evidence, not an original-media campaign. */
#define main native_group_death_fixture_unused_main
#include "test_dm1_native_group_continuation_pc34_compat.c"
#undef main
#include "dm1_pc34_door_square_native_timeline.h"
static struct DungeonDoor_Compat door;
static unsigned char rawDoor[4];
static struct TickResult_Compat result;

static int prepare_death(int partial,int *groupSlot)
{
    DM1_F0267GroupPhysicalRequestPc34 move;
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    int sourceReturn=-1,fillers[8];
    RT_CHECK(prepare_sparse_native_owners());
    /* Keep the unrelated actual C14 beyond this C01's phase. */
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,7,&source,&payload));
    source.map_time=DM1_MAP_TIME_MAKE(1,200);payload.fireAtTick=200;
    RT_CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(&f.world.timeline,7,&source,&payload,1));
    f.world.projectiles.entries[0].scheduledAtTick=200;
    memset(&door,0,sizeof(door));memset(rawDoor,0,sizeof(rawDoor));
    door.next=THING_ENDOFLIST;door.button=1;rt_word(rawDoor,THING_ENDOFLIST);rt_word(rawDoor+2,1u<<6);
    f.things.doors=&door;f.things.doorCount=f.things.thingCounts[0]=f.dungeon.header.thingCounts[0]=1;
    f.things.rawThingData[0]=rawDoor;f.squares[0][1]=DUNGEON_ELEMENT_DOOR<<5;
    RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,0,THING_ENDOFLIST,0,0,1));
    memset(&move,0,sizeof(move));move.groupThing=THING_TYPE_GROUP<<10;
    move.sourceMapX=move.sourceMapY=1;move.destinationMapY=1;
    memset(&result,0,sizeof(result));
    RT_CHECK(F0267_DM1_GROUP_MovePhysicalWithContext_Compat(&f.world,&move,&result,NULL,&sourceReturn)&&sourceReturn==0);
    RT_CHECK(F0739_TIMELINE_NativeDeleteGroupEventsF0181_Compat(&f.world.timeline,0,1,1)==1);
    /* Genuine C20 allocation/removal makes the new actual F0180 C37 sparse. */
    for(int n=0;n<8;n++) {
        fillers[n]=f.world.timeline.nativePool.firstUnusedIndex;
        RT_CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&f.world,0));
    }
    *groupSlot=f.world.timeline.nativePool.firstUnusedIndex;
    RT_CHECK(F0180_DM1_GROUP_StartWanderingOnLoadedChain_Compat(&f.world,THING_TYPE_GROUP<<10,0,0,1));
    for(int n=0;n<8;n++)RT_CHECK(F0734_TIMELINE_NativeRemove_Compat(&f.world.timeline,fillers[n],NULL,NULL));
    RT_CHECK(*groupSlot>f.world.timeline.count&&f.c14.eventIndex==7&&rt_group_owners(&f,0,0,1)==1);
    unsigned char sourceActiveIndex=f.rawGroups[5];
    f.groups[0].count=partial?1:0;f.groups[0].cells=partial?4:0xff;
    f.groups[0].health[0]=1;f.groups[0].health[1]=partial?100:0;
    set_group_behavior(partial?DM1_BEHAVIOR_ATTACK:DM1_BEHAVIOR_WANDER,
                       partial?AI_STATE_ATTACK:AI_STATE_WANDER);
    f.rawGroups[5]=sourceActiveIndex; /* real ACTIVE alias, not packed cells */
    f.world.creatureAI[0].groupCells=f.groups[0].cells;
    f.squares[0][1]=(f.squares[0][1]&~7u)|1u; /* horizontal closing obstruction */
    return 1;
}
static int add_c01(void)
{
    struct TimelineEvent_Compat e;memset(&e,0,sizeof(e));
    e.kind=TIMELINE_EVENT_DOOR_ANIMATE;e.fireAtTick=100;e.mapY=1;
    e.aux0=-1;e.aux1=DM1_EFFECT_CLEAR;e.aux4=91;
    return F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world,&e);
}
static int dispatch_death(void)
{
    DM1RuntimeContext_Compat context;memset(&context,0,sizeof(context));
    context.projectileSourceProfileBound=1;context.projectileSourceProfile=DM1_F0216_SOURCE_PC34;
    memset(&result,0,sizeof(result));
    RT_CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context)==1);
    RT_CHECK(!f.world.pc34NativeTimelineFault&&!f.world.pc34NativeDispatchActive);
    return 1;
}
static int killed_all(void)
{
    int groupSlot;ProjectileOwnerSnapshot projectile;
    struct DM1_Event_V1 source;struct TimelineEvent_Compat payload;
    RT_CHECK(prepare_death(0,&groupSlot)&&capture_projectile(&projectile)&&add_c01());
    RT_CHECK(dispatch_death());
    /* F0213's death smoke may genuinely reuse the freed physical slot. */
    if(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,groupSlot,&source,&payload))
        RT_CHECK(source.type<29||source.type>41);
    RT_CHECK(f.groups[0].next==THING_NONE&&rt_read(f.rawGroups)==THING_NONE&&
        !f.groups[0].health[0]&&rt_group_owners(&f,0,0,1)==0&&rt_ai_owners(&f)==0);
    for(int slot=0;slot<f.world.timeline.capacity;slot++)if(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,slot,&source,&payload))
        RT_CHECK(!(source.type>=29&&source.type<=41&&DM1_MAP_TIME_MAP(source.map_time)==0&&source.b_mapX==0&&source.b_mapY==1));
    RT_CHECK(projectile_unchanged(&projectile));
    return 1;
}
static int killed_some(void)
{
    int groupSlot,deletedSlot,remappedSlot;
    ProjectileOwnerSnapshot projectile;
    struct DM1_Event_V1 source;struct TimelineEvent_Compat payload;
    RT_CHECK(prepare_death(1,&groupSlot));
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,groupSlot,&source,&payload));
    source.type=DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0;payload.aux2=source.type;
    source.map_time=DM1_MAP_TIME_MAKE(0,150);payload.fireAtTick=150;
    RT_CHECK(F0733_TIMELINE_NativeSchedule_Compat(&f.world.timeline,&source,&payload,&deletedSlot));
    source.type=DM1_EVENT_UPDATE_ASPECT_CREATURE_0+1;payload.aux2=source.type;
    RT_CHECK(F0733_TIMELINE_NativeSchedule_Compat(&f.world.timeline,&source,&payload,&remappedSlot));
    RT_CHECK(capture_projectile(&projectile)&&add_c01()&&dispatch_death());
    RT_CHECK(f.groups[0].count==0&&f.groups[0].health[0]>=95&&rt_group_owners(&f,0,0,1)==1);
    if(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,deletedSlot,&source,&payload))
        RT_CHECK(source.type!=DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0);
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,remappedSlot,&source,&payload)&&
        source.type==DM1_EVENT_UPDATE_ASPECT_CREATURE_0&&payload.aux2==source.type&&
        source.map_time==DM1_MAP_TIME_MAKE(0,150));
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,groupSlot,&source,&payload)&&
        source.type==DM1_EVENT_UPDATE_ASPECT_CREATURE_0+3&&payload.aux2==source.type);
    RT_CHECK(projectile_unchanged(&projectile));
    return 1;
}
static int offparty_survivor_ignores_cm3(void)
{
    int groupSlot;ProjectileOwnerSnapshot projectile;
    RT_CHECK(prepare_death(0,&groupSlot));
    f.groups[0].health[0]=100;rt_word(f.rawGroups+6,100);
    memset(&result,0,sizeof(result));
    RT_CHECK(F0003_WORLD_TransitionPartyMapWithResult_Compat(&f.world,1,&result));
    RT_CHECK(f.world.partyMapIndex==1&&f.world.party.mapIndex==1&&rt_ai_owners(&f)==0);
    RT_CHECK(capture_projectile(&projectile)&&add_c01()&&dispatch_death());
    RT_CHECK(f.groups[0].health[0]>=95&&f.groups[0].health[0]<=96);
    for(int physical=0;physical<f.world.timeline.capacity;physical++) {
        struct DM1_Event_V1 source;struct TimelineEvent_Compat payload;
        if(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,physical,&source,&payload))
            RT_CHECK(source.type!=DM1_EVENT_REACTION_DANGER_ON_SQUARE);
    }
    RT_CHECK(projectile_unchanged(&projectile));
    return 1;
}
int main(void)
{
    if(!killed_all()||!killed_some()||!offparty_survivor_ignores_cm3())return 1;
    puts("PASS actual native C01/F0191 killed-all and killed-some sparse EVENT cleanup with physical C14 preservation");
    return 0;
}
