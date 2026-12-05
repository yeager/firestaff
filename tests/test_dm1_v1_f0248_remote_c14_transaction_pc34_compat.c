/* Native source-only C06 -> C07 insertion ahead of genuine off-party C49.
 * No fabricated C14, future launch, or copied solver output. */
#include "dm1_v1_resident_tp_fixture.h"
static ResidentTpFixture f;
static struct DungeonSensor_Compat sensors[2];
#define sensor sensors[0]
static unsigned char rawSensor[16];
#define second sensors[1]
static int run(const char *mode)
{
 struct TimelineEvent_Compat c06;struct TickResult_Compat r;
 int delay=!strcmp(mode,"same")?2:!strcmp(mode,"later")?3:1;
 int gate=!strcmp(mode,"gate")||!strcmp(mode,"gate-bad")||!strcmp(mode,"gate-once");
 int bad=!strncmp(mode,"bad-",4)||!strcmp(mode,"gate-bad"),full=!strcmp(mode,"full");
 int once=bad||!strcmp(mode,"once")||!strcmp(mode,"gate-once");
 int initialData=gate?0x10:1,finalData=gate?0x11:0;
 int sensorType=gate?DM1_SENSOR_WALL_AND_OR_GATE:DM1_SENSOR_WALL_COUNTDOWN;
 struct ProjectileInstance_Compat before;struct RngState_Compat rng;
 RT_CHECK(rt_init(&f,1));
 memset(&sensor,0,sizeof(sensor));memset(rawSensor,0,sizeof(rawSensor));
 sensor.next=THING_ENDOFLIST;sensor.sensorType=(unsigned char)sensorType;
 sensor.sensorData=(unsigned short)initialData;sensor.effect=DM1_EFFECT_SET;sensor.value=(unsigned char)delay;
 sensor.onceOnly=(unsigned char)once;
 sensor.targetMapX=0;sensor.targetMapY=1;
 f.things.sensors=&sensor;f.things.sensorCount=f.things.thingCounts[3]=f.dungeon.header.thingCounts[3]=1;
 f.things.rawThingData[3]=rawSensor;
 rt_word(rawSensor,THING_ENDOFLIST);rt_word(rawSensor+2,(unsigned)(initialData<<7)|sensorType);
 rt_word(rawSensor+4,((unsigned)delay<<7)|((unsigned)once<<2));rt_word(rawSensor+6,1<<11);
 f.squares[0][0]=DUNGEON_ELEMENT_WALL<<5;
 f.squares[0][1]=DUNGEON_ELEMENT_FAKEWALL<<5;
 RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,0x0c00,THING_ENDOFLIST,0,0,0));
 /* Publish the real C06 first, so its public enqueue cannot itself be the
  * C14-index fault under test. F0212/F0219 must subsequently own that index. */
 memset(&c06,0,sizeof(c06));c06.kind=TIMELINE_EVENT_SQUARE_STATE;c06.fireAtTick=102;
 c06.mapIndex=0;c06.mapX=c06.mapY=0;c06.cell=0;c06.aux0=DM1_EVENT_WALL;c06.aux1=gate?DM1_EFFECT_SET:DM1_EFFECT_CLEAR;
 RT_CHECK(F0721_TIMELINE_Schedule_Compat(&f.world.timeline,&c06));
 if(full){
  second=sensor;second.next=THING_ENDOFLIST;second.targetMapY=2;
  sensor.next=0x0c01;rt_word(rawSensor,0x0c01);
  f.things.sensorCount=f.things.thingCounts[3]=f.dungeon.header.thingCounts[3]=2;
  memcpy(rawSensor+8,rawSensor,8);rt_word(rawSensor+8,THING_ENDOFLIST);rt_word(rawSensor+14,2<<11);
  f.squares[0][2]=DUNGEON_ELEMENT_FAKEWALL<<5;
  for(int i=f.world.timeline.count;i<TIMELINE_QUEUE_CAPACITY-1;i++){
   struct TimelineEvent_Compat filler;memset(&filler,0,sizeof(filler));
   filler.kind=TIMELINE_EVENT_STATUS_TIMEOUT;filler.fireAtTick=1000+(unsigned)i;filler.aux0=100+i;
   RT_CHECK(F0721_TIMELINE_Schedule_Compat(&f.world.timeline,&filler));
  }
 }
 RT_CHECK(rt_launch(&f));RT_CHECK(rt_dispatch(&f,101,&r)==1);
 int beforeIndex=rt_c49_index(&f);
 RT_CHECK(beforeIndex==1&&f.c14.eventIndex==beforeIndex&&rt_read(f.rawC14+6)==(unsigned)beforeIndex);
 RT_CHECK(f.world.timeline.events[beforeIndex].fireAtTick==104);
 RT_CHECK(f.world.projectiles.entries[0].mapIndex==1&&f.world.projectiles.entries[0].mapX==1&&f.world.projectiles.entries[0].cell==0&&f.world.projectiles.entries[0].kineticEnergy==80&&f.world.projectiles.entries[0].attack==40);
 before=f.world.projectiles.entries[0];rng=f.world.masterRng;
 if(!strcmp(mode,"bad-raw")){f.c14.eventIndex=0;rt_word(f.rawC14+6,1);}
 if(!strcmp(mode,"bad-typed")){f.c14.eventIndex=THING_NONE;rt_word(f.rawC14+6,1);}
 if(!strcmp(mode,"bad-sentinel")){f.c14.eventIndex=THING_NONE;rt_word(f.rawC14+6,THING_NONE);}
 if(!strcmp(mode,"bad-free")){f.c14.next=THING_NONE;rt_word(f.rawC14,THING_NONE);}
 if(!strcmp(mode,"bad-runtime")||!strcmp(mode,"gate-bad"))f.world.projectiles.entries[0].reserved3=0;
 if(bad)before=f.world.projectiles.entries[0];
 RT_CHECK(rt_dispatch(&f,102,&r)==1);
 int actual=rt_c49_index(&f);
 fprintf(stderr,"C006 insertion actualC49index%d typed%u raw%u queue%d sensorData%d rawTypeData%04x\n",actual,f.c14.eventIndex,rt_read(f.rawC14+6),f.world.timeline.count,sensor.sensorData,rt_read(rawSensor+2));
 if(bad){
  RT_CHECK(sensor.onceOnly==1&&rt_read(rawSensor+4)==(unsigned)((delay<<7)|4));
  RT_CHECK(sensor.sensorData==initialData&&rt_read(rawSensor+2)==(unsigned)((initialData<<7)|sensorType));
  RT_CHECK(f.world.timeline.count==1&&actual==0&&f.world.timeline.events[0].fireAtTick==104);
  RT_CHECK(!memcmp(&before,&f.world.projectiles.entries[0],sizeof(before))&&rng.seed==f.world.masterRng.seed);
  RT_CHECK(f.squares[0][1]==(DUNGEON_ELEMENT_FAKEWALL<<5));return 1;
 }
 RT_CHECK(sensor.sensorData==finalData&&rt_read(rawSensor+2)==(unsigned)((finalData<<7)|(once?0:sensorType))&&sensor.sensorType==(once?0:sensorType));
 RT_CHECK(sensor.onceOnly==once&&rt_read(rawSensor+4)==(unsigned)((delay<<7)|(once<<2)));
 RT_CHECK(f.world.timeline.count==(full?TIMELINE_QUEUE_CAPACITY:2)&&actual==(delay==1?1:0));
 if(full)RT_CHECK(second.sensorData==1&&rt_read(rawSensor+10)==((1<<7)|DM1_SENSOR_WALL_COUNTDOWN));
 const struct TimelineEvent_Compat *out=&f.world.timeline.events[delay==1?0:1];
 RT_CHECK(out->kind==TIMELINE_EVENT_SQUARE_STATE&&out->fireAtTick==(unsigned)(102+delay)&&out->mapIndex==0&&out->mapX==0&&out->mapY==1&&out->cell==0&&out->aux0==DM1_EVENT_FAKEWALL&&out->aux1==DM1_EFFECT_SET);
 RT_CHECK(f.squares[0][1]==(DUNGEON_ELEMENT_FAKEWALL<<5));
 RT_CHECK(!memcmp(&before,&f.world.projectiles.entries[0],sizeof(before))&&rng.seed==f.world.masterRng.seed);
 RT_CHECK(f.c14.eventIndex==actual&&rt_read(f.rawC14+6)==(unsigned)actual);
 RT_CHECK(f.c14.next==THING_ENDOFLIST&&rt_read(f.rawC14)==THING_ENDOFLIST&&f.c14.slot==0xff83&&rt_read(f.rawC14+2)==0xff83);
 RT_CHECK(f.rawC14[4]==80&&f.rawC14[5]==40&&f.c14.kineticEnergy==80&&f.c14.attack==40);
 unsigned short physical=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,1,1,0);
 RT_CHECK(physical==(THING_TYPE_PROJECTILE<<10)&&F0512_DUNGEON_GetThingNext_Compat(&f.things,physical)==THING_ENDOFLIST);
 RT_CHECK(f.world.timeline.events[actual].fireAtTick==104&&f.world.timeline.events[actual].aux0==0&&f.world.timeline.events[actual].mapIndex==1&&f.world.timeline.events[actual].mapX==1&&f.world.timeline.events[actual].cell==0);
 return 1;
}
int main(int argc,char **argv){return run(argc>1?argv[1]:"early")?0:1;}
