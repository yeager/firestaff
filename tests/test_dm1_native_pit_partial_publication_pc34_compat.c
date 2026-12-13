/* Source-shaped native C09 -> F0249 -> actual resident F0267 fall.
 * All formation/health/type/seed declarations precede genuine F0195.
 * This targets compaction/publication, not full pit fear/smoke parity. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_pc34_door_square_native_timeline.h"
static ResidentTpFixture f;
static int actual_partial_fall(void)
{
    struct TickResult_Compat result;
    struct TimelineEvent_Compat event, payload;
    struct DM1_Event_V1 source;
    DM1RuntimeContext_Compat context;
    int physical=-1, wandering=0;
    RT_CHECK(rt_init(&f,0));
    /* Replace the cold C01->C04 source chain by the loaded C04 alone.
     * These are fixture declarations before F0196/F0195, not repairs. */
    f.things.teleporterCount=f.things.thingCounts[1]=f.dungeon.header.thingCounts[1]=0;
    f.heads[0]=THING_TYPE_GROUP<<10;
    f.squares[0][4]=(DUNGEON_ELEMENT_PIT<<5)|DUNGEON_SQUARE_MASK_THING_LIST;
    f.maps[0].level=0;f.maps[1].level=1;
    f.maps[0].allowedCreatureTypes[0]=f.maps[1].allowedCreatureTypes[0]=10;
    f.groups[0].creatureType=10;f.groups[0].count=3;
    f.groups[0].cells=0xe4;f.groups[0].direction=DIR_EAST;
    for(int i=0;i<4;i++)f.groups[0].health[i]=(unsigned short)(i==1?1:1000);
    rt_group_raw(&f,0);
    f.world.party.mapX=f.world.party.mapY=0;
    f.world.party.champions[0].cell=0;
    f.world.party.champions[0].stamina.current=f.world.party.champions[0].stamina.maximum=500;
    f.world.party.champions[0].food=f.world.party.champions[0].water=1500;
    f.world.masterRng.seed=2;
    RT_CHECK(F0859_LIFECYCLE_Init_Compat(&f.world.lifecycle,&f.world.party));
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline,100,32));
    memset(&result,0,sizeof(result));
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world,&result)==1);
    RT_CHECK(f.rawGroups[5]==0&&f.world.pc34ActiveGroupDirections[0]==0x55&&
        f.world.creatureAI[0].groupDirection==DIR_EAST&&f.world.creatureAI[0].groupCells==0xe4);
    memset(&context,0,sizeof(context));context.leaderHandThing=THING_NONE;
    memset(&event,0,sizeof(event));event.kind=TIMELINE_EVENT_SQUARE_STATE;
    event.fireAtTick=100;event.mapX=event.mapY=1;
    event.aux0=DM1_EVENT_PIT;event.aux1=DM1_EFFECT_SET;event.aux4=1;
    RT_CHECK(F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world,&event));
    memset(&result,0,sizeof(result));
    RT_CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context)>=1);
    fprintf(stderr,"NATIVE_PIT_PARTIAL T%u fault%d count%d cells%02x raw5%02x HP%u/%u/%u/%u AIowners%d\n",
        f.world.gameTick,f.world.pc34NativeTimelineFault,f.groups[0].count,f.groups[0].cells,
        f.rawGroups[5],f.groups[0].health[0],f.groups[0].health[1],f.groups[0].health[2],f.groups[0].health[3],rt_ai_owners(&f));
    RT_CHECK(!f.world.pc34NativeTimelineFault&&f.groups[0].count==2&&f.groups[0].cells==0x38);
    RT_CHECK(rt_group_owners(&f,0,1,1)==0&&rt_group_owners(&f,1,1,1)==1&&rt_ai_owners(&f)==0);
    /* Each actual fall damage is17..22. Descending F0191 visits the old
     * fourth lane before removing lane1; F0190 leaves that unused word stale. */
    for(int i=0;i<3;i++)RT_CHECK(f.groups[0].health[i]>=978&&f.groups[0].health[i]<=983);
    RT_CHECK(f.groups[0].health[3]==f.groups[0].health[2]);
    for(int i=0;i<4;i++)RT_CHECK(rt_read(f.rawGroups+6+2*i)==f.groups[0].health[i]);
    RT_CHECK(f.rawGroups[5]==0x38&&f.groups[0].direction==DIR_EAST&&
        ((rt_read(f.rawGroups+14)>>8)&3)==DIR_EAST);
    for(int first=0;F0732_TIMELINE_NativeNextSlot_Compat(&f.world.timeline,first,&physical,&source,&payload);first=physical+1)
        if(source.type==37&&payload.aux0==0){RT_CHECK(payload.mapIndex==1&&payload.mapX==1&&payload.mapY==1);++wandering;}
    RT_CHECK(wandering==1&&F0729a_TIMELINE_ValidateNativePC34_Compat(&f.world.timeline));
    return 1;
}
static int actual_partial_fall_into_party_map(void)
{
    struct TickResult_Compat result;
    struct TimelineEvent_Compat event, payload;
    struct DM1_Event_V1 source;
    DM1RuntimeContext_Compat context;
    int physical=-1, wandering=0;
    RT_CHECK(rt_init(&f,0));
    /* Replace the cold C01->C04 source chain by the loaded C04 alone.
     * These are fixture declarations before F0196/F0195, not repairs. */
    f.things.teleporterCount=f.things.thingCounts[1]=f.dungeon.header.thingCounts[1]=0;
    f.heads[0]=THING_TYPE_GROUP<<10;
    f.squares[0][4]=(DUNGEON_ELEMENT_PIT<<5)|DUNGEON_SQUARE_MASK_THING_LIST;
    f.maps[0].level=0;f.maps[1].level=1;
    f.maps[0].allowedCreatureTypes[0]=f.maps[1].allowedCreatureTypes[0]=10;
    f.groups[0].creatureType=10;f.groups[0].count=3;
    f.groups[0].cells=0xe4;f.groups[0].direction=DIR_EAST;
    for(int i=0;i<4;i++)f.groups[0].health[i]=(unsigned short)(i==1?1:1000);
    rt_group_raw(&f,0);
    f.world.partyMapIndex=f.world.party.mapIndex=1;
    f.world.party.mapX=f.world.party.mapY=0;
    f.world.party.champions[0].cell=0;
    f.world.party.champions[0].stamina.current=f.world.party.champions[0].stamina.maximum=500;
    f.world.party.champions[0].food=f.world.party.champions[0].water=1500;
    f.world.masterRng.seed=2;
    RT_CHECK(F0859_LIFECYCLE_Init_Compat(&f.world.lifecycle,&f.world.party));
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline,100,32));
    memset(&result,0,sizeof(result));
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world,&result)==0);
    RT_CHECK(rt_ai_owners(&f)==0&&f.world.creatureAICount==0&&f.rawGroups[5]==0xe4);
    memset(&context,0,sizeof(context));context.leaderHandThing=THING_NONE;
    memset(&event,0,sizeof(event));event.kind=TIMELINE_EVENT_SQUARE_STATE;
    event.fireAtTick=100;event.mapX=event.mapY=1;
    event.aux0=DM1_EVENT_PIT;event.aux1=DM1_EFFECT_SET;event.aux4=1;
    RT_CHECK(F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world,&event));
    memset(&result,0,sizeof(result));
    RT_CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context)>=1);
    fprintf(stderr,"NATIVE_PIT_PARTIAL_INTO_PARTY T%u fault%d count%d cells%02x raw5%02x HP%u/%u/%u/%u AIowners%d\n",
        f.world.gameTick,f.world.pc34NativeTimelineFault,f.groups[0].count,f.groups[0].cells,
        f.rawGroups[5],f.groups[0].health[0],f.groups[0].health[1],f.groups[0].health[2],f.groups[0].health[3],rt_ai_owners(&f));
    RT_CHECK(!f.world.pc34NativeTimelineFault&&f.groups[0].count==2&&f.groups[0].cells==0x38);
    RT_CHECK(rt_group_owners(&f,0,1,1)==0&&rt_group_owners(&f,1,1,1)==1&&rt_ai_owners(&f)==1);
    /* Each actual fall damage is17..22. Descending F0191 visits the old
     * fourth lane before removing lane1; F0190 leaves that unused word stale. */
    for(int i=0;i<3;i++)RT_CHECK(f.groups[0].health[i]>=978&&f.groups[0].health[i]<=983);
    RT_CHECK(f.groups[0].health[3]==f.groups[0].health[2]);
    for(int i=0;i<4;i++)RT_CHECK(rt_read(f.rawGroups+6+2*i)==f.groups[0].health[i]);
    /* Fresh F0183 publishes three E directions into the new ACTIVE row;
     * unused fourth direction starts zero, unlike the retained old row. */
    RT_CHECK(f.rawGroups[5]==0&&f.world.pc34ActiveGroupSourceSlotValid[0]==1&&
        f.world.pc34ActiveGroupSourceSlot[0]==0&&f.world.creatureAI[0].reserved0==0&&
        f.world.creatureAI[0].groupMapIndex==1&&f.world.creatureAI[0].groupMapX==1&&
        f.world.creatureAI[0].groupMapY==1&&f.world.creatureAI[0].groupCells==0x38&&
        f.world.pc34ActiveGroupDirections[0]==0x15&&f.world.creatureAI[0].groupDirection==DIR_EAST&&
        f.groups[0].direction==DIR_EAST&&((rt_read(f.rawGroups+14)>>8)&3)==DIR_EAST);
    for(int first=0;F0732_TIMELINE_NativeNextSlot_Compat(&f.world.timeline,first,&physical,&source,&payload);first=physical+1)
        if(source.type==37&&payload.aux0==0){RT_CHECK(payload.mapIndex==1&&payload.mapX==1&&payload.mapY==1);++wandering;}
    RT_CHECK(wandering==1&&F0729a_TIMELINE_ValidateNativePC34_Compat(&f.world.timeline));
    return 1;
}
static int actual_full_fall_death(void)
{
    struct TickResult_Compat result;
    struct TimelineEvent_Compat event, payload;
    struct DM1_Event_V1 source;
    DM1RuntimeContext_Compat context;
    int physical=-1;
    RT_CHECK(rt_init(&f,0));
    /* Replace the cold C01->C04 source chain by the loaded C04 alone.
     * These are fixture declarations before F0196/F0195, not repairs. */
    f.things.teleporterCount=f.things.thingCounts[1]=f.dungeon.header.thingCounts[1]=0;
    f.heads[0]=THING_TYPE_GROUP<<10;
    f.squares[0][4]=(DUNGEON_ELEMENT_PIT<<5)|DUNGEON_SQUARE_MASK_THING_LIST;
    f.maps[0].level=0;f.maps[1].level=1;
    f.maps[0].allowedCreatureTypes[0]=f.maps[1].allowedCreatureTypes[0]=10;
    f.groups[0].creatureType=10;f.groups[0].count=3;
    f.groups[0].cells=0xe4;f.groups[0].direction=DIR_EAST;
    for(int i=0;i<4;i++)f.groups[0].health[i]=1;
    rt_group_raw(&f,0);
    f.world.party.mapX=f.world.party.mapY=0;
    f.world.party.champions[0].cell=0;
    f.world.party.champions[0].stamina.current=f.world.party.champions[0].stamina.maximum=500;
    f.world.party.champions[0].food=f.world.party.champions[0].water=1500;
    f.world.masterRng.seed=2;
    RT_CHECK(F0859_LIFECYCLE_Init_Compat(&f.world.lifecycle,&f.world.party));
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline,100,32));
    memset(&result,0,sizeof(result));
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world,&result)==1);
    RT_CHECK(f.rawGroups[5]==0&&f.world.pc34ActiveGroupDirections[0]==0x55&&
        f.world.creatureAI[0].groupDirection==DIR_EAST&&f.world.creatureAI[0].groupCells==0xe4);
    memset(&context,0,sizeof(context));context.leaderHandThing=THING_NONE;
    memset(&event,0,sizeof(event));event.kind=TIMELINE_EVENT_SQUARE_STATE;
    event.fireAtTick=100;event.mapX=event.mapY=1;
    event.aux0=DM1_EVENT_PIT;event.aux1=DM1_EFFECT_SET;event.aux4=1;
    RT_CHECK(F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world,&event));
    memset(&result,0,sizeof(result));
    RT_CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context)>=1);
    fprintf(stderr,"NATIVE_PIT_FULL T%u fault%d Next%04x rawNext%04x HP%u/%u/%u/%u AIowners%d\n",
        f.world.gameTick,f.world.pc34NativeTimelineFault,f.groups[0].next,rt_read(f.rawGroups),
        f.groups[0].health[0],f.groups[0].health[1],f.groups[0].health[2],f.groups[0].health[3],rt_ai_owners(&f));
    RT_CHECK(!f.world.pc34NativeTimelineFault&&f.groups[0].next==THING_NONE&&rt_read(f.rawGroups)==THING_NONE);
    RT_CHECK(rt_group_owners(&f,0,1,1)==0&&rt_group_owners(&f,1,1,1)==0&&rt_ai_owners(&f)==0);
    for(int i=0;i<4;i++)RT_CHECK(f.groups[0].health[i]==0&&rt_read(f.rawGroups+6+2*i)==0);
    /* Freed C04 raw byte5 remains historical ACTIVE alias, not a new owner. */
    RT_CHECK(f.rawGroups[5]==0&&f.groups[0].slot==THING_ENDOFLIST);
    for(int first=0;F0732_TIMELINE_NativeNextSlot_Compat(&f.world.timeline,first,&physical,&source,&payload);first=physical+1)
        RT_CHECK(!(source.type>=29&&source.type<=41&&payload.aux0==0));
    RT_CHECK(F0729a_TIMELINE_ValidateNativePC34_Compat(&f.world.timeline));
    return 1;
}

int main(void)
{
    if(!actual_partial_fall()||!actual_partial_fall_into_party_map()||!actual_full_fall_death())return 1;
    puts("PASS native C09 partial fall HP/formation/physical ownership");return 0;
}
