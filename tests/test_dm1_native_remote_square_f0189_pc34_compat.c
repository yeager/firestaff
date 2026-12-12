/* Constructed public63e source inputs, not original-media/native boot.
 * EN-PC34 keeps its registered F0268 priority-zero profile policy. */
#define main remote_square_existing_birth_main
#include "test_dm1_native_projectile_birth_pc34_compat.c"
#undef main
#include "dm1_v1_sensor_trigger_pc34_compat.h"
static struct DungeonGroup_Compat remoteGroup;
static unsigned char remoteRawGroup[16];
static struct DungeonSensor_Compat remoteSensor;
static unsigned char remoteRawSensor[8];
static void rw(unsigned char* p,unsigned v){p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);}
static int remote_fixture(int native,int full)
{
 struct Dm1SensorEditionPolicy_Compat policy;struct TickResult_Compat boot={0};
 struct ProjectileCreateInput_Compat launch;int slot;
 CHECK(init_fixture(full?2:8,3));
 CHECK(DM1_V1_SensorEditionPolicy_ResolveGraphicsMd5_Compat("fa6b1aa29e191418713bf2cda93d962e",&policy));
 CHECK(policy.f0268PriorityByEffect==0); /* actual registered EN-PC profile policy */
 f.dungeon.dm1SensorEditionPolicyBound=1;
 f.dungeon.dm1SensorFloorC005PartyTypeFix=policy.floorC005PartyTypeFix;
 f.dungeon.dm1SensorFloorC009Supported=policy.floorC009Supported;
 f.dungeon.dm1SensorFloorC009VersionLimit=policy.floorC009VersionLimit;
 f.dungeon.dm1SensorF0268PriorityByEffect=policy.f0268PriorityByEffect;
 memset(&remoteGroup,0,sizeof(remoteGroup));memset(remoteRawGroup,0,16);
 remoteGroup.next=remoteGroup.slot=THING_ENDOFLIST;remoteGroup.creatureType=15;
 remoteGroup.cells=255;remoteGroup.health[0]=100;
 rw(remoteRawGroup,THING_ENDOFLIST);rw(remoteRawGroup+2,THING_ENDOFLIST);
 remoteRawGroup[4]=15;remoteRawGroup[5]=255;rw(remoteRawGroup+6,100);
 f.things.groups=&remoteGroup;f.things.groupCount=f.things.thingCounts[4]=f.dungeon.header.thingCounts[4]=1;
 f.things.rawThingData[4]=remoteRawGroup;
 memset(&remoteSensor,0,sizeof(remoteSensor));memset(remoteRawSensor,0,8);
 remoteSensor.next=THING_ENDOFLIST;remoteSensor.sensorType=DM1_SENSOR_FLOOR_CREATURE;
 remoteSensor.onceOnly=1;remoteSensor.effect=DM1_EFFECT_HOLD;remoteSensor.value=15;
 remoteSensor.targetMapY=1;remoteSensor.localMultiple=128;
 rw(remoteRawSensor,THING_ENDOFLIST);rw(remoteRawSensor+2,DM1_SENSOR_FLOOR_CREATURE);
 rw(remoteRawSensor+4,(1u<<2)|(DM1_EFFECT_HOLD<<3)|(15u<<7));rw(remoteRawSensor+6,1u<<11);
 f.things.sensors=&remoteSensor;f.things.sensorCount=f.things.thingCounts[3]=f.dungeon.header.thingCounts[3]=1;
 f.things.rawThingData[3]=remoteRawSensor;
 f.map.creatureTypeCount=1;f.map.allowedCreatureTypes[0]=15;
 CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,4<<10,THING_ENDOFLIST,0,0,0));
 CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,3<<10,THING_ENDOFLIST,0,0,0));
 memset(&f.world,0,sizeof(f.world));f.world.dungeon=&f.dungeon;f.world.things=&f.things;
 CHECK(F0881_WORLD_InitDefault_Compat(&f.world,1));
 f.world.gameTick=100;f.world.partyMapIndex=f.world.party.mapIndex=0;
 f.world.party.mapX=0;f.world.party.mapY=1;f.world.party.championCount=1;
 f.world.party.champions[0].present=1;f.world.party.champions[0].hp.current=100;
 CHECK(native?F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline,100,full?2:8):F0720_TIMELINE_Init_Compat(&f.world.timeline,100));
 CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
 CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world,&boot)==1);
 if(native){
  CHECK(f.world.pc34ActiveGroupSourceSlotValid[0]==1&&f.world.pc34ActiveGroupSourceSlot[0]==0);
  /* Declared PREINPUT native GROUP union boundary; F0183 projection remains
   * separately open. No mutation after F0189/input is used to pass proof. */
  remoteRawGroup[5]=(unsigned char)f.world.pc34ActiveGroupSourceSlot[0];
 }
 /* Genuine unrelated future projectile; no artificial queue filler. */
 make_launch(&launch,1,0);launch.mapX=launch.mapY=1;
 CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&launch,&slot)&&slot==0);
 CHECK(f.world.timeline.count==2&&!f.world.pc34NativeTimelineFault);
 return 0;
}
static int remote_case(int native,int full)
{
 static struct TimelineQueue_Compat before;
 struct DM1_Event_V1 c14Event,c37Event,source;struct TimelineEvent_Compat c14Payload,c37Payload,payload;
 struct DungeonProjectile_Compat c14;struct ProjectileInstance_Compat live;unsigned char raw14[8];
 struct TickResult_Compat result={0};int c14Slot,c37Slot=-1,count=0,rc;unsigned seed;
 CHECK(!remote_fixture(native,full));
 c14=f.c14[0];live=f.world.projectiles.entries[0];memcpy(raw14,f.rawC14[0],8);
 c14Slot=c14.eventIndex;before=f.world.timeline;seed=f.world.masterRng.seed;
 if(native){
  CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,c14Slot,&c14Event,&c14Payload));
  for(int n=0;n<f.world.timeline.capacity;n++)if(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,n,&source,&payload)&&source.type==37){c37Slot=n;c37Event=source;c37Payload=payload;}
  CHECK(c37Slot>=0);
 }
 rc=F0189_ORCH_DeleteGroup_Compat(&f.world,0,0,0,&result);
 CHECK(remoteSensor.sensorType==DM1_SENSOR_DISABLED&&(read_u16(remoteRawSensor+2)&127u)==0);
 CHECK(!remoteGroup.health[0]&&!read_u16(remoteRawGroup+6));
 CHECK(!memcmp(&live,&f.world.projectiles.entries[0],sizeof(live)));
 if(native)CHECK(!memcmp(&c14,&f.c14[0],sizeof(c14))&&!memcmp(raw14,f.rawC14[0],8));
 else { /* Compact C37 removal legitimately rebases the queued owner. */
  c14.eventIndex=f.c14[0].eventIndex;rw(raw14+6,c14.eventIndex);
  CHECK(!memcmp(&c14,&f.c14[0],sizeof(c14))&&!memcmp(raw14,f.rawC14[0],8)&&
   F0890g_ORCH_ValidateF0218ImpactOwner_Compat(&f.world,0));
 }
 CHECK(f.world.masterRng.seed==seed);
 {unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,0,0,0);
  int steps=0,groups=0,sensors=0;
  while(thing!=THING_ENDOFLIST){CHECK(thing!=THING_NONE&&steps++<16384);
   groups+=THING_GET_TYPE(thing)==4;sensors+=THING_GET_TYPE(thing)==3;
   thing=F0512_DUNGEON_GetThingNext_Compat(&f.things,thing);
  }
  CHECK(groups==0&&sensors==1);
 }
 if(native)CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,c14Slot,&source,&payload)&&
  !memcmp(&source,&c14Event,sizeof(source))&&!memcmp(&payload,&c14Payload,sizeof(payload)));
 if(full){
  CHECK(native&&!rc&&f.world.pc34NativeTimelineFault&&remoteGroup.next!=THING_NONE&&f.world.creatureAICount==1);
  CHECK(!memcmp(&before,&f.world.timeline,sizeof(before)));
  CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,c37Slot,&source,&payload)&&
   !memcmp(&source,&c37Event,sizeof(source))&&!memcmp(&payload,&c37Payload,sizeof(payload)));
  CHECK(F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,0,0,0)!=(4<<10));
 }else{
  CHECK(rc&&!f.world.pc34NativeTimelineFault&&remoteGroup.next==THING_NONE&&f.world.creatureAICount==0);
  for(int n=0;n<(native?f.world.timeline.capacity:f.world.timeline.count);n++){
   if(native){if(!F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,n,&source,&payload))continue;}
   else payload=f.world.timeline.events[n];
   if(payload.kind!=TIMELINE_EVENT_SQUARE_STATE||payload.aux0!=DM1_EVENT_CORRIDOR)continue;
   CHECK(payload.fireAtTick==115&&payload.mapIndex==0&&payload.mapX==0&&payload.mapY==1&&
    payload.cell==0&&payload.aux1==DM1_EFFECT_CLEAR&&payload.aux4==0);
   if(native)CHECK(source.type==DM1_EVENT_CORRIDOR&&source.map_time==115&&source.priority==0&&
    source.b_mapX==0&&source.b_mapY==1&&source.c_cell==0&&source.c_effect==DM1_EFFECT_CLEAR);
   count++;
  }
  CHECK(count==1&&f.world.timeline.count==2);
 }
 F0883_WORLD_Free_Compat(&f.world);return 0;
}
int main(void)
{
 CHECK(!remote_case(0,0));CHECK(!remote_case(1,0));CHECK(!remote_case(1,1));
 puts("PASS source remote C05 through real F0189; constructed public-layout component");return 0;
}
