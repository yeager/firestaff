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
int main(void)
{
    if(!run_case(0)||!run_case(1)||!run_case(2))return 1;
    puts("PASS native F0248 disabled/other-cell no-op and malformed-owner rejection");return 0;
}
