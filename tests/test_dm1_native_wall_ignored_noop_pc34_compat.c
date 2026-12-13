/* Native F0248 ignored-owner success; genuine F0195 and canonical C06.
 * Reuses resident source-table geometry; no clock, event or AI repair. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_pc34_door_square_native_timeline.h"
static ResidentTpFixture f;
static struct DungeonSensor_Compat sensor;
static unsigned char rawSensor[8];
static int run_case(int mode)
{
    struct TickResult_Compat result={0};
    struct TimelineEvent_Compat payload={0};struct DM1_Event_V1 source;
    struct DungeonGroup_Compat groupBefore;
    unsigned char sensorBefore[8];uint32_t rngBefore;
    int physical=-1,rc;
    RT_CHECK(rt_init(&f,0));
    memset(&sensor,0,sizeof(sensor));memset(rawSensor,0,sizeof(rawSensor));
    sensor.next=THING_ENDOFLIST;
    sensor.sensorType=(unsigned char)(mode==1?DM1_SENSOR_WALL_SINGLE_PROJ_LAUNCHER_EXPLOSION:0);
    sensor.sensorData=0;sensor.localMultiple=37|(9<<8);
    rt_word(rawSensor,sensor.next);rt_word(rawSensor+2,sensor.sensorType);
    rt_word(rawSensor+6,(unsigned)sensor.localMultiple<<4);
    if(mode==2)rawSensor[2]=1; /* Cold malformed raw/typed owner, not a repair. */
    f.things.sensors=&sensor;f.things.sensorCount=f.things.thingCounts[3]=f.dungeon.header.thingCounts[3]=1;
    f.things.rawThingData[3]=rawSensor;
    f.squares[0][0]=DUNGEON_ELEMENT_WALL<<5;
    RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,
        (unsigned short)((1<<14)|(THING_TYPE_SENSOR<<10)),THING_ENDOFLIST,0,0,0));
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline,100,16));
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world,&result)==1);
    groupBefore=f.groups[0];rngBefore=f.world.masterRng.seed;memcpy(sensorBefore,rawSensor,8);
    payload.kind=TIMELINE_EVENT_SQUARE_STATE;payload.fireAtTick=100;
    payload.cell=2;payload.aux0=DM1_EVENT_WALL;payload.aux1=DM1_EFFECT_SET;
    RT_CHECK(DM1_PC34_DoorSquare_PackNew(&payload,&source)&&
        F0733_TIMELINE_NativeSchedule_Compat(&f.world.timeline,&source,&payload,&physical));
    memset(&result,0,sizeof(result));
    rc=F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result);
    RT_CHECK(mode==2?(rc==-1&&f.world.pc34NativeTimelineFault):(rc==1&&!f.world.pc34NativeTimelineFault));
    RT_CHECK(f.world.gameTick==100&&f.world.masterRng.seed==rngBefore&&
        !memcmp(&groupBefore,&f.groups[0],sizeof(groupBefore))&&
        !memcmp(sensorBefore,rawSensor,8)&&!f.world.projectiles.count&&!result.emissionCount&&
        f.world.timeline.count==1&&F0729a_TIMELINE_ValidateNativePC34_Compat(&f.world.timeline));
    return 1;
}
/* Source-shaped Riddle chain: C006616(cell0)->C006135(cell3).
 * All rows/links precede actual F0196/F0730/F0195 admission. */
static struct DungeonSensor_Compat counters[617],counterBefore[617];
static unsigned char rawCounters[617*8],rawCounterBefore[617*8];
static int countdown_case(int positive,int malformed)
{
 struct TickResult_Compat result={0};
 struct TimelineEvent_Compat payload={0},groupPayload,afterPayload;
 struct DM1_Event_V1 source,groupSource,afterSource;
 struct DungeonGroup_Compat groupBefore;
 struct CreatureAIState_Compat aiBefore[GAMEWORLD_CREATURE_AI_CAPACITY];
 unsigned char rawGroupBefore[16];uint32_t rngBefore;
 int physical=-1,groupPhysical=-1,rc;
 RT_CHECK(rt_init(&f,0));
 memset(counters,0,sizeof(counters));memset(rawCounters,0,sizeof(rawCounters));
 for(int i=0;i<617;i++){counters[i].next=THING_NONE;rt_word(rawCounters+8*i,THING_NONE);}
 const int indices[2]={616,135};
 for(int owner=0;owner<2;owner++){
  int i=indices[owner];struct DungeonSensor_Compat *v=&counters[i];unsigned char *raw=rawCounters+8*i;
  v->next=THING_ENDOFLIST;v->sensorType=DM1_SENSOR_WALL_COUNTDOWN;
  v->sensorData=(unsigned short)(positive&&owner==0);v->value=1;
  v->effect=(unsigned char)(owner==0?DM1_EFFECT_CLEAR:DM1_EFFECT_SET);
  v->targetMapX=0;v->targetMapY=1;v->localMultiple=1u<<7;
  rt_word(raw,v->next);rt_word(raw+2,(v->sensorData<<7)|v->sensorType);
  rt_word(raw+4,(v->value<<7)|(v->effect<<3));rt_word(raw+6,1u<<11);
 }
 if(malformed)rawCounters[616*8+2]^=0x80; /* Cold disagreement, never repaired. */
 f.things.sensors=counters;f.things.sensorCount=f.things.thingCounts[3]=f.dungeon.header.thingCounts[3]=617;
 f.things.rawThingData[3]=rawCounters;f.squares[0][0]=DUNGEON_ELEMENT_WALL<<5;
 f.squares[0][1]=DUNGEON_ELEMENT_CORRIDOR<<5;
 RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,
  (unsigned short)((THING_TYPE_SENSOR<<10)|616),THING_ENDOFLIST,0,0,0));
 RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,
  (unsigned short)((3u<<14)|(THING_TYPE_SENSOR<<10)|135),THING_ENDOFLIST,0,0,0));
 RT_CHECK(counters[616].next==0xcc87&&counters[135].next==THING_ENDOFLIST);
 RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
 RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline,100,16));
 RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world,&result)==1);
 RT_CHECK(F0735_TIMELINE_NativePeek_Compat(&f.world.timeline,&groupPhysical,&groupSource,&groupPayload)&&groupSource.type==DM1_EVENT_UPDATE_BEHAVIOR_GROUP);
 groupBefore=f.groups[0];memcpy(rawGroupBefore,f.rawGroups,16);memcpy(aiBefore,f.world.creatureAI,sizeof(aiBefore));
 rngBefore=f.world.masterRng.seed;memcpy(counterBefore,counters,sizeof(counters));memcpy(rawCounterBefore,rawCounters,sizeof(rawCounters));
 payload.kind=TIMELINE_EVENT_SQUARE_STATE;payload.fireAtTick=100;
 payload.cell=0;payload.aux0=DM1_EVENT_WALL;payload.aux1=positive?DM1_EFFECT_CLEAR:DM1_EFFECT_SET;
 RT_CHECK(DM1_PC34_DoorSquare_PackNew(&payload,&source)&&
  F0733_TIMELINE_NativeSchedule_Compat(&f.world.timeline,&source,&payload,&physical));
 memset(&result,0,sizeof(result));rc=F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result);
 fprintf(stderr,"native countdown case positive%d malformed%d rc%d fault%d GT%u queue%d data616/%u135/%u\n",positive,malformed,rc,f.world.pc34NativeTimelineFault,f.world.gameTick,f.world.timeline.count,counters[616].sensorData,counters[135].sensorData);
 RT_CHECK(malformed?(rc==-1&&f.world.pc34NativeTimelineFault):(rc==1&&!f.world.pc34NativeTimelineFault));
 RT_CHECK(f.world.gameTick==100&&f.world.masterRng.seed==rngBefore&&
  !memcmp(&groupBefore,&f.groups[0],sizeof(groupBefore))&&!memcmp(rawGroupBefore,f.rawGroups,16)&&
  !memcmp(aiBefore,f.world.creatureAI,sizeof(aiBefore))&&
  F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,groupPhysical,&afterSource,&afterPayload)&&
  !memcmp(&groupSource,&afterSource,sizeof(groupSource))&&!memcmp(&groupPayload,&afterPayload,sizeof(groupPayload))&&
  !f.world.projectiles.count&&!result.emissionCount&&F0729a_TIMELINE_ValidateNativePC34_Compat(&f.world.timeline));
 if(positive){
  counterBefore[616].sensorData=0;rt_word(rawCounterBefore+616*8+2,DM1_SENSOR_WALL_COUNTDOWN);
  RT_CHECK(f.world.timeline.count==2&&F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,physical,&afterSource,&afterPayload));
  RT_CHECK(afterSource.type==DM1_EVENT_CORRIDOR&&afterSource.priority==0&&
   afterSource.map_time==DM1_MAP_TIME_MAKE(0,101)&&afterSource.b_mapX==0&&afterSource.b_mapY==1&&
   afterSource.c_cell==0&&afterSource.c_effect==DM1_EFFECT_CLEAR&&
   afterPayload.kind==TIMELINE_EVENT_SQUARE_STATE&&afterPayload.fireAtTick==101&&
   afterPayload.mapIndex==0&&afterPayload.mapX==0&&afterPayload.mapY==1&&
   afterPayload.aux0==DM1_EVENT_CORRIDOR&&afterPayload.aux1==DM1_EFFECT_CLEAR);
 }else RT_CHECK(f.world.timeline.count==1&&!F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,physical,&afterSource,&afterPayload));
 RT_CHECK(!memcmp(counterBefore,counters,sizeof(counters))&&!memcmp(rawCounterBefore,rawCounters,sizeof(rawCounters)));
 return 1;
}

int main(void)
{
    if(!run_case(0)||!run_case(1)||!run_case(2)||!countdown_case(0,0)||!countdown_case(1,0)||!countdown_case(0,1))return 1;
    puts("PASS native F0248 disabled/other-cell/latched-zero no-op, positive countdown publication and malformed-owner rejection");return 0;
}
