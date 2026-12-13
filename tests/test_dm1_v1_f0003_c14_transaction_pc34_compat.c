/* Source-shaped F0003/F0194/F0195 transaction rollback, not media parity.
 * Pointed-to raw/typed C14 pools must remain staged with their event queue. */
#include "dm1_v1_resident_tp_fixture.h"
static ResidentTpFixture f;
static struct GameWorld_Compat beforeWorld;
static int run(int success)
{
    struct TickResult_Compat result;struct TimelineEvent_Compat ev;
    struct DungeonGroup_Compat beforeGroups[2];unsigned char beforeRawGroups[32],beforeRaw[8];
    struct DungeonProjectile_Compat beforeTyped;
    RT_CHECK(rt_init(&f,1));
    f.world.creatureAICount=f.world.pc34ActiveGroupSourceCount=0;
    memset(f.squares[0],DUNGEON_ELEMENT_CORRIDOR<<5,9);memset(f.columns,0,sizeof(f.columns));
    for(int i=0;i<8;i++)f.heads[i]=THING_NONE;
    f.things.groupCount=f.things.thingCounts[THING_TYPE_GROUP]=f.dungeon.header.thingCounts[THING_TYPE_GROUP]=success?1:2;
    for(int i=0;i<f.things.groupCount;i++){
        f.groups[i]=f.groups[0];f.groups[i].health[0]=200;rt_group_raw(&f,i);
        f.squares[1][2+i]|=DUNGEON_SQUARE_MASK_THING_LIST;f.heads[i]=(THING_TYPE_GROUP<<10)|i;
    }f.columns[6]=1;
    RT_CHECK(rt_launch(&f)&&rt_dispatch(&f,101,&result));
    RT_CHECK(f.world.timeline.count==1&&rt_c49_index(&f)==0&&f.world.timeline.events[0].fireAtTick==104&&f.c14.eventIndex==0&&rt_read(f.rawC14+6)==0);
    memset(&ev,0,sizeof(ev));ev.kind=TIMELINE_EVENT_CREATURE_REACTION;ev.fireAtTick=110;
    ev.mapIndex=1;ev.mapX=2;ev.aux0=0;ev.aux1=CREATURE_TYPE_WIZARD_EYE;ev.aux2=37;ev.aux4=0x100;
    RT_CHECK(F0721_TIMELINE_Schedule_Compat(&f.world.timeline,&ev));
    memset(&ev,0,sizeof(ev));ev.kind=TIMELINE_EVENT_SQUARE_STATE;ev.fireAtTick=1000;ev.aux0=DM1_EVENT_CORRIDOR;
    while(f.world.timeline.count<TIMELINE_QUEUE_CAPACITY){ev.aux3=f.world.timeline.count;RT_CHECK(F0721_TIMELINE_Schedule_Compat(&f.world.timeline,&ev));}
    f.world.gameTick=f.world.timeline.nowTick=102;beforeWorld=f.world;beforeTyped=f.c14;
    memcpy(beforeRaw,f.rawC14,8);memcpy(beforeGroups,f.groups,sizeof(beforeGroups));memcpy(beforeRawGroups,f.rawGroups,32);
    struct DungeonProjectile_Compat *typedPointer=f.things.projectiles;
    unsigned char *rawPointer=f.things.rawThingData[THING_TYPE_PROJECTILE];
    memset(&result,0,sizeof(result));int rc=F0003_WORLD_TransitionPartyMapWithResult_Compat(&f.world,1,&result);
    RT_CHECK(f.things.projectiles==typedPointer&&f.things.rawThingData[THING_TYPE_PROJECTILE]==rawPointer);
    if(success){
        RT_CHECK(rc&&f.world.partyMapIndex==1&&f.world.party.mapIndex==1&&f.world.creatureAICount==1);
        RT_CHECK(rt_c49_index(&f)==1&&f.c14.eventIndex==1&&rt_read(f.rawC14+6)==1);
        beforeTyped.eventIndex=1;beforeRaw[6]=1;
        RT_CHECK(!memcmp(&beforeTyped,&f.c14,sizeof(f.c14))&&!memcmp(beforeRaw,f.rawC14,8));
    }else{
        RT_CHECK(!rc&&!memcmp(&beforeWorld,&f.world,sizeof(f.world)));
        RT_CHECK(!memcmp(&beforeTyped,&f.c14,sizeof(f.c14))&&!memcmp(beforeRaw,f.rawC14,8));
        RT_CHECK(!memcmp(beforeGroups,f.groups,sizeof(beforeGroups))&&!memcmp(beforeRawGroups,f.rawGroups,32));
        RT_CHECK(result.emissionCount==0&&rt_c49_index(&f)==0);
    }return 1;
}
/* Native control: GROUP.C F0195:1123-1130 and DUNGEON.C F0159:1664-1676
 * must retain a real C04->C14 source chain during a map handoff. The C14
 * is born through public F0212; no slot/event/index is injected or retimed. */
static int native_case(int malformedCount)
{
    struct TickResult_Compat result;
    struct ProjectileCreateInput_Compat launch;
    struct DM1_Event_V1 sourceBefore,sourceAfter;
    struct TimelineEvent_Compat payloadBefore,payloadAfter;
    struct DungeonGroup_Compat groupsBefore[2];
    struct DungeonProjectile_Compat typedBefore;
    struct ProjectileInstance_Compat liveBefore;
    unsigned char rawGroupsBefore[32],rawC14Before[8];
    int slot=-1,physical;
    static const unsigned short columns[6]={0,0,1,1,2,2};
    RT_CHECK(rt_init(&f,0));
    /* All declarations precede native admission. */
    for(int m=0;m<2;m++)memset(f.squares[m],DUNGEON_ELEMENT_CORRIDOR<<5,9);
    memcpy(f.columns,columns,sizeof(columns));
    for(int i=0;i<8;i++)f.heads[i]=THING_NONE;
    f.things.teleporterCount=f.things.thingCounts[THING_TYPE_TELEPORTER]=f.dungeon.header.thingCounts[THING_TYPE_TELEPORTER]=0;
    f.things.rawThingData[THING_TYPE_TELEPORTER]=NULL;
    f.things.groupCount=f.dungeon.header.thingCounts[THING_TYPE_GROUP]=2;
    f.things.thingCounts[THING_TYPE_GROUP]=malformedCount?1:2;
    for(int i=0;i<2;i++) {
        memset(&f.groups[i],0,sizeof(f.groups[i]));
        f.groups[i].next=f.groups[i].slot=THING_ENDOFLIST;
        f.groups[i].creatureType=CREATURE_TYPE_WIZARD_EYE;
        f.groups[i].cells=0xff;f.groups[i].health[0]=100;
        rt_group_raw(&f,i);
    }
    f.squares[0][4]|=DUNGEON_SQUARE_MASK_THING_LIST;
    f.squares[1][0]|=DUNGEON_SQUARE_MASK_THING_LIST;
    f.heads[0]=THING_TYPE_GROUP<<10;f.heads[1]=(THING_TYPE_GROUP<<10)|1;
    csb_v1_projectile_speed_normalization_set(0);
    RT_CHECK(F0859_LIFECYCLE_Init_Compat(&f.world.lifecycle,&f.world.party));
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline,100,32));
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroups_Compat(&f.world)==1);
    RT_CHECK(f.world.creatureAICount==1&&f.world.creatureAI[0].reserved0==0);
    if(!malformedCount) {
        memset(&launch,0,sizeof(launch));
        launch.category=PROJECTILE_CATEGORY_MAGICAL;launch.subtype=PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
        launch.ownerKind=PROJECTILE_OWNER_CHAMPION;launch.ownerIndex=0;
        launch.mapIndex=0;launch.mapX=launch.mapY=1;launch.direction=1;launch.cell=1;
        launch.kineticEnergy=80;launch.attack=40;launch.stepEnergy=10;
        launch.firstMoveGraceFlag=1;launch.currentTick=100;launch.associatedThing=0xff83;
        RT_CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&launch,&slot)&&slot==0);
        RT_CHECK(f.groups[0].next==((THING_TYPE_PROJECTILE<<10)|(1<<14))&&
            rt_read(f.rawGroups)==f.groups[0].next&&
            F0512_DUNGEON_GetThingNext_Compat(&f.things,THING_TYPE_GROUP<<10)==f.groups[0].next&&
            F0512_DUNGEON_GetThingNext_Compat(&f.things,f.groups[0].next)==THING_ENDOFLIST);
        physical=f.c14.eventIndex;
        RT_CHECK(physical>=0&&physical<f.world.timeline.nativePool.maxEvents&&
            physical<TIMELINE_QUEUE_STORAGE_CAPACITY&&rt_read(f.rawC14+6)==(unsigned)physical);
        /* Read the C14's actual physical owner; no heap-position assumption. */
        memcpy(&sourceBefore,&f.world.timeline.nativePool.events[physical],sizeof(sourceBefore));
        memcpy(&payloadBefore,&f.world.timeline.events[physical],sizeof(payloadBefore));
        RT_CHECK(sourceBefore.type==DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS&&
            sourceBefore.map_time==DM1_MAP_TIME_MAKE(0,101)&&
            (unsigned)(sourceBefore.b_mapX|((unsigned)sourceBefore.b_mapY<<8))==f.groups[0].next&&
            payloadBefore.kind==TIMELINE_EVENT_PROJECTILE_MOVE&&payloadBefore.aux0==0&&
            payloadBefore.mapIndex==0&&payloadBefore.mapX==1&&payloadBefore.mapY==1&&
            payloadBefore.cell==1&&payloadBefore.fireAtTick==101);
    } else physical=-1;
    memcpy(&typedBefore,&f.c14,sizeof(typedBefore));
    memcpy(&liveBefore,&f.world.projectiles.entries[0],sizeof(liveBefore));
    memcpy(rawC14Before,f.rawC14,sizeof(rawC14Before));
    memcpy(&beforeWorld,&f.world,sizeof(beforeWorld));
    memcpy(groupsBefore,f.groups,sizeof(groupsBefore));memcpy(rawGroupsBefore,f.rawGroups,sizeof(rawGroupsBefore));
    unsigned char *rawPointer=f.things.rawThingData[THING_TYPE_GROUP];
    memset(&result,0,sizeof(result));
    int rc=F0003_WORLD_TransitionPartyMapWithResult_Compat(&f.world,1,&result);
    fprintf(stderr,"NATIVE_F0003_C04_C14 malformedCount%d rc%d map%d AI%d fault%d events%d\n",
        malformedCount,rc,f.world.partyMapIndex,f.world.creatureAICount,f.world.pc34NativeTimelineFault,f.world.timeline.count);
    RT_CHECK(f.things.rawThingData[THING_TYPE_GROUP]==rawPointer);
    if(malformedCount) {
        RT_CHECK(!rc&&!memcmp(&beforeWorld,&f.world,sizeof(beforeWorld))&&
            !memcmp(groupsBefore,f.groups,sizeof(groupsBefore))&&
            !memcmp(rawGroupsBefore,f.rawGroups,sizeof(rawGroupsBefore))&&result.emissionCount==0&&
            !memcmp(&typedBefore,&f.c14,sizeof(typedBefore))&&
            !memcmp(&liveBefore,&f.world.projectiles.entries[0],sizeof(liveBefore))&&
            !memcmp(rawC14Before,f.rawC14,sizeof(rawC14Before)));
    } else {
        RT_CHECK(rc&&f.world.partyMapIndex==1&&f.world.party.mapIndex==1&&
            f.world.creatureAICount==1&&f.world.creatureAI[0].reserved0==1&&f.world.pc34NativeTimelineFault==0);
        RT_CHECK(!memcmp(&typedBefore,&f.c14,sizeof(typedBefore))&&
            !memcmp(&liveBefore,&f.world.projectiles.entries[0],sizeof(liveBefore))&&
            !memcmp(rawC14Before,f.rawC14,sizeof(rawC14Before)));
        memcpy(&sourceAfter,&f.world.timeline.nativePool.events[physical],sizeof(sourceAfter));
        memcpy(&payloadAfter,&f.world.timeline.events[physical],sizeof(payloadAfter));
        RT_CHECK(!memcmp(&sourceBefore,&sourceAfter,sizeof(sourceBefore))&&
            !memcmp(&payloadBefore,&payloadAfter,sizeof(payloadBefore))&&F0729a_TIMELINE_ValidateNativePC34_Compat(&f.world.timeline));
        RT_CHECK(rt_group_owners(&f,0,1,1)==1&&
            F0512_DUNGEON_GetThingNext_Compat(&f.things,THING_TYPE_GROUP<<10)==f.groups[0].next&&
            F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,1,0,0)==((THING_TYPE_GROUP<<10)|1)&&
            f.groups[1].next==THING_ENDOFLIST&&
            f.rawGroups[5]==f.groups[0].cells&&f.rawGroups[21]==f.world.pc34ActiveGroupSourceSlot[0]&&
            f.groups[0].health[0]==100&&f.groups[1].health[0]==100);
    }
    return 1;
}
int main(int argc,char **argv)
{
    if(argc>1&&!strcmp(argv[1],"native"))return native_case(0)&&native_case(1)?0:1;
    return run(argc>1&&!strcmp(argv[1],"success"))?0:1;
}
