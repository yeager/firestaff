/* Native source C005: unchanged Data/non-HOLD/false output is a valid void
 * F0248 traversal, not an insertion/owner failure. No runtime edits here. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_pc34_door_square_native_timeline.h"
static ResidentTpFixture f;
static struct DungeonSensor_Compat gate;
static unsigned char rawGate[8];
static int actual_and_case(int positive,int malformed)
{
    struct TickResult_Compat result={0};
    struct TimelineEvent_Compat payload={0},groupPayload,afterPayload;
    struct DM1_Event_V1 source,groupSource,afterSource;
    struct DungeonGroup_Compat groupBefore;
    struct DungeonSensor_Compat gateTypedBefore;
    struct CreatureAIState_Compat aiBefore[GAMEWORLD_CREATURE_AI_CAPACITY];
    unsigned char rawGroupBefore[16],gateBefore[8];uint32_t rngBefore;
    int physical=-1,groupPhysical=-1,rc;
    RT_CHECK(rt_init(&f,0));
    memset(&gate,0,sizeof(gate));memset(rawGate,0,sizeof(rawGate));
    gate.next=THING_ENDOFLIST;gate.sensorType=DM1_SENSOR_WALL_AND_OR_GATE;
    gate.sensorData=4;gate.effect=DM1_EFFECT_SET;gate.value=1;
    gate.targetMapX=0;gate.targetMapY=1;gate.localMultiple=1u<<7;
    rt_word(rawGate,gate.next);rt_word(rawGate+2,(4u<<7)|DM1_SENSOR_WALL_AND_OR_GATE);
    rt_word(rawGate+4,1u<<7);rt_word(rawGate+6,1u<<11);
    if(malformed)rawGate[2]^=0x80; /* Cold raw/typed disagreement, never repaired. */
    f.things.sensors=&gate;f.things.sensorCount=f.things.thingCounts[3]=f.dungeon.header.thingCounts[3]=1;
    f.things.rawThingData[3]=rawGate;
    f.squares[0][0]=DUNGEON_ELEMENT_WALL<<5;f.squares[0][1]=DUNGEON_ELEMENT_CORRIDOR<<5;
    RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,
        THING_TYPE_SENSOR<<10,THING_ENDOFLIST,0,0,0));
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline,100,16));
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world,&result)==1);
    RT_CHECK(F0735_TIMELINE_NativePeek_Compat(&f.world.timeline,&groupPhysical,&groupSource,&groupPayload)&&
        groupSource.type==DM1_EVENT_UPDATE_BEHAVIOR_GROUP);
    groupBefore=f.groups[0];memcpy(rawGroupBefore,f.rawGroups,16);memcpy(aiBefore,f.world.creatureAI,sizeof(aiBefore));
    rngBefore=f.world.masterRng.seed;memcpy(gateBefore,rawGate,8);gateTypedBefore=gate;
    payload.kind=TIMELINE_EVENT_SQUARE_STATE;payload.fireAtTick=100;
    payload.cell=positive?2:3;payload.aux0=DM1_EVENT_WALL;payload.aux1=DM1_EFFECT_CLEAR;
    RT_CHECK(DM1_PC34_DoorSquare_PackNew(&payload,&source)&&
        F0733_TIMELINE_NativeSchedule_Compat(&f.world.timeline,&source,&payload,&physical));
    memset(&result,0,sizeof(result));rc=F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result);
    fprintf(stderr,"NATIVE_AND_UNCHANGED positive%d malformed%d rc%d fault%d GT%u data%u queue%d\n",
        positive,malformed,rc,f.world.pc34NativeTimelineFault,f.world.gameTick,gate.sensorData,f.world.timeline.count);
    RT_CHECK(malformed?(rc==-1&&f.world.pc34NativeTimelineFault):(rc==1&&!f.world.pc34NativeTimelineFault));
    RT_CHECK(f.world.gameTick==100&&f.world.masterRng.seed==rngBefore&&
        !memcmp(&groupBefore,&f.groups[0],sizeof(groupBefore))&&!memcmp(rawGroupBefore,f.rawGroups,16)&&
        !memcmp(aiBefore,f.world.creatureAI,sizeof(aiBefore))&&
        F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,groupPhysical,&afterSource,&afterPayload)&&
        !memcmp(&groupSource,&afterSource,sizeof(groupSource))&&!memcmp(&groupPayload,&afterPayload,sizeof(groupPayload))&&
        !f.world.projectiles.count&&!result.emissionCount&&F0729a_TIMELINE_ValidateNativePC34_Compat(&f.world.timeline));
    if(positive){
        rt_word(gateBefore+2,DM1_SENSOR_WALL_AND_OR_GATE);gateTypedBefore.sensorData=0;
        RT_CHECK(gate.sensorData==0&&f.world.timeline.count==2&&
            F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,physical,&afterSource,&afterPayload));
        RT_CHECK(afterSource.type==DM1_EVENT_CORRIDOR&&afterSource.priority==0&&
            afterSource.map_time==DM1_MAP_TIME_MAKE(0,101)&&afterSource.b_mapX==0&&afterSource.b_mapY==1&&
            afterSource.c_cell==0&&afterSource.c_effect==DM1_EFFECT_SET&&
            afterPayload.kind==TIMELINE_EVENT_SQUARE_STATE&&afterPayload.fireAtTick==101&&
            afterPayload.mapIndex==0&&afterPayload.mapX==0&&afterPayload.mapY==1&&
            afterPayload.aux0==DM1_EVENT_CORRIDOR&&afterPayload.aux1==DM1_EFFECT_SET);
    }else RT_CHECK(gate.sensorData==4&&f.world.timeline.count==1&&
        !F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,physical,&afterSource,&afterPayload));
    RT_CHECK(!memcmp(&gateTypedBefore,&gate,sizeof(gate))&&!memcmp(gateBefore,rawGate,8)&&gate.sensorType==DM1_SENSOR_WALL_AND_OR_GATE&&
        gate.next==THING_ENDOFLIST&&!gate.onceOnly&&!gate.revertEffect);
    return 1;
}
int main(void)
{
    if(!actual_and_case(0,0)||!actual_and_case(1,0)||!actual_and_case(0,1))return 1;
    puts("PASS native AND unchanged no-op, positive publication and malformed owner");return 0;
}
