/* Constructed public9f source inputs, not original-media/native boot.
 * EN-PC34 gives a clear effect priority 3 (MOVESENS.C F0268:1020-1029). */
#define main remote_square_existing_birth_main
#include "test_dm1_native_projectile_birth_pc34_compat.c"
#undef main
#include "dm1_v1_sensor_trigger_pc34_compat.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
static struct DungeonGroup_Compat remoteGroup;
static unsigned char remoteRawGroup[16];
static struct DungeonSensor_Compat remoteSensor;
static unsigned char remoteRawSensor[8];
static struct DungeonExplosion_Compat burstC15[4];static unsigned char burstRaw15[16];
static void rw(unsigned char* p,unsigned v){p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);}
static int remote_fixture(int native,int full,int burst)
{
 struct Dm1SensorEditionPolicy_Compat policy;struct TickResult_Compat boot={0};
 struct ProjectileCreateInput_Compat launch;int slot;
 CHECK(init_fixture(full?(burst?3:2):8,3));
 CHECK(DM1_V1_SensorEditionPolicy_ResolveGraphicsMd5_Compat("fa6b1aa29e191418713bf2cda93d962e",&policy));
 CHECK(policy.f0268PriorityByEffect==1); /* MOVESENS.C F0268:1020-1029 I34E: clear 3, toggle 2, set 1 */
 f.dungeon.dm1SensorEditionPolicyBound=1;
 f.dungeon.dm1SensorFloorC005PartyTypeFix=policy.floorC005PartyTypeFix;
 f.dungeon.dm1SensorFloorC009Supported=policy.floorC009Supported;
 f.dungeon.dm1SensorFloorC009VersionLimit=policy.floorC009VersionLimit;
 f.dungeon.dm1SensorF0268PriorityByEffect=policy.f0268PriorityByEffect;
 memset(&remoteGroup,0,sizeof(remoteGroup));memset(remoteRawGroup,0,16);
 remoteGroup.next=remoteGroup.slot=THING_ENDOFLIST;remoteGroup.creatureType=(unsigned char)(burst?0:15);
 remoteGroup.cells=255;remoteGroup.health[0]=(unsigned short)(burst?1:100);
 rw(remoteRawGroup,THING_ENDOFLIST);rw(remoteRawGroup+2,THING_ENDOFLIST);
 remoteRawGroup[4]=remoteGroup.creatureType;remoteRawGroup[5]=255;rw(remoteRawGroup+6,remoteGroup.health[0]);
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
 f.map.creatureTypeCount=1;f.map.allowedCreatureTypes[0]=remoteGroup.creatureType;
 CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,4<<10,THING_ENDOFLIST,0,0,0));
 CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,3<<10,THING_ENDOFLIST,0,0,0));
 memset(burstC15,0,sizeof(burstC15));memset(burstRaw15,255,sizeof(burstRaw15));
 for(int n=0;n<4;n++){burstC15[n].next=THING_NONE;burstC15[n].type=127;burstC15[n].centered=1;burstC15[n].attack=255;}
 f.things.explosions=burstC15;f.things.explosionCount=f.things.thingCounts[15]=f.dungeon.header.thingCounts[15]=4;
 f.things.rawThingData[15]=burstRaw15;
 memset(&f.world,0,sizeof(f.world));f.world.dungeon=&f.dungeon;f.world.things=&f.things;
 CHECK(F0881_WORLD_InitDefault_Compat(&f.world,1));
 f.world.gameTick=100;f.world.partyMapIndex=f.world.party.mapIndex=0;
 f.world.party.mapX=0;f.world.party.mapY=1;f.world.party.championCount=1;
 f.world.party.champions[0].present=1;f.world.party.champions[0].hp.current=100;
 CHECK(native?F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline,100,full?(burst?3:2):8):F0720_TIMELINE_Init_Compat(&f.world.timeline,100));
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
 CHECK(!remote_fixture(native,full,0));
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
 if(native&&full)CHECK(remoteRawGroup[5]==0&&remoteGroup.cells==255&&
  remoteGroup.next==THING_ENDOFLIST&&read_u16(remoteRawGroup)==THING_ENDOFLIST);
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
    payload.cell==0&&payload.aux1==DM1_EFFECT_CLEAR&&payload.aux4==3);
   if(native)CHECK(source.type==DM1_EVENT_CORRIDOR&&source.map_time==115&&source.priority==3&&
    source.b_mapX==0&&source.b_mapY==1&&source.c_cell==0&&source.c_effect==DM1_EFFECT_CLEAR);
   count++;
  }
  CHECK(count==1&&f.world.timeline.count==2);
 }
 F0883_WORLD_Free_Compat(&f.world);return 0;
}
/* Actor type0 is C00_CREATURE_GIANT_SCORPION_SCORPION (DEFS.H:1339).
 * Genuine F0213/C25 publication fills the final slot before initial-burst
 * F0191 calls F0190/F0189. No paid-cast or direct-hit claim is made. */
static unsigned original_random(uint32_t* seed,unsigned modulus)
{
 *seed=*seed*UINT32_C(3141592621)+11u;return ((*seed>>8)&65535u)%modulus;
}
static int scorpion_burst_case(int full)
{
 struct ExplosionCreateInput_Compat input={0};struct DM1CreatureInfo_Compat info;
 struct DM1_Event_V1 beforeC14,beforeC37,source;struct TimelineEvent_Compat beforePayload14,beforePayload37,payload;
 struct DungeonProjectile_Compat owner;struct ProjectileInstance_Compat live;unsigned char raw14[8],nonHealth[8];
 int c14Slot,c37Slot=-1,rc,fire=0,smoke=0,remote=0;uint32_t expectedRng;unsigned burstAttack,range,damage;
 CHECK(!remote_fixture(1,full,1));
 CHECK(F0890d_ORCH_GetCreatureInfoForWorld_Compat(&f.world,0,&info)&&
  !(info.attributes&0x0200)&&!(info.attributes&0x0040)&&((info.resistances>>4)&15)!=15&&remoteGroup.slot==THING_ENDOFLIST);
 CHECK(remoteGroup.health[0]==1&&remoteRawGroup[5]==0&&remoteGroup.cells==255);
 CHECK(remoteGroup.next==(3<<10)&&read_u16(remoteRawGroup)==(3<<10));
 memcpy(nonHealth,remoteRawGroup,6);memcpy(nonHealth+6,remoteRawGroup+14,2);
 c14Slot=f.c14[0].eventIndex;owner=f.c14[0];live=f.world.projectiles.entries[0];memcpy(raw14,f.rawC14[0],8);
 CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,c14Slot,&beforeC14,&beforePayload14));
 for(int n=0;n<f.world.timeline.capacity;n++)if(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,n,&source,&payload)&&source.type==37){c37Slot=n;beforeC37=source;beforePayload37=payload;}
 CHECK(c37Slot==0&&c14Slot==1&&f.world.timeline.count==2&&
  beforeC37.map_time==101&&beforeC14.map_time==101&&f.world.timeline.nativePool.timeline[0]==1);
 /* Independent PROJEXPL F0213 + GROUP F0191 one-resident draw prefix. */
 expectedRng=f.world.masterRng.seed;burstAttack=128u+original_random(&expectedRng,128u)+1u;
 burstAttack-=original_random(&expectedRng,((unsigned)(info.resistances>>4)&15u)*2u+1u);
 range=(burstAttack>>3)+1u;damage=burstAttack-range+original_random(&expectedRng,range*2u);
 CHECK(damage>=1);
 input.explosionType=C000_EXPLOSION_FIREBALL;input.attack=255;
 input.mapIndex=input.mapX=input.mapY=0;input.currentTick=100;input.centered=1;
 input.ownerKind=PROJECTILE_OWNER_CHAMPION;input.ownerIndex=0;input.creatorProjectileSlot=-1;
 rc=F0887_ORCH_CreateSourceExplosion_Compat(&f.world,&input,0);
 CHECK(!remoteGroup.health[0]&&!read_u16(remoteRawGroup+6)&&remoteSensor.sensorType==DM1_SENSOR_DISABLED);
 CHECK(!memcmp(&owner,&f.c14[0],sizeof(owner))&&!memcmp(&live,&f.world.projectiles.entries[0],sizeof(live))&&!memcmp(raw14,f.rawC14[0],8));
 CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,c14Slot,&source,&payload)&&
  !memcmp(&source,&beforeC14,sizeof(source))&&!memcmp(&payload,&beforePayload14,sizeof(payload)));
 for(int n=0;n<f.world.timeline.capacity;n++){
  if(!F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,n,&source,&payload))continue;
  if(source.type==DM1_EVENT_CORRIDOR){CHECK(source.map_time==115&&source.priority==3&&source.b_mapX==0&&source.b_mapY==1&&source.c_cell==0&&source.c_effect==DM1_EFFECT_CLEAR);remote++;}
  if(source.type==25){unsigned thing=source.c_cell|((unsigned)source.c_effect<<8);unsigned index=THING_GET_INDEX(thing);
   CHECK(THING_GET_TYPE(thing)==15&&index<4&&burstC15[index].next!=THING_NONE&&
    payload.kind==TIMELINE_EVENT_EXPLOSION_ADVANCE&&payload.aux0>=0&&payload.aux0<EXPLOSION_LIST_CAPACITY&&
    f.world.explosions.entries[payload.aux0].sourceC15Fingerprint==(uint32_t)payload.aux3);
   fire+=burstC15[index].type==0;smoke+=burstC15[index].type==40;
  }
 }
 CHECK(fire==1&&f.world.masterRng.seed==expectedRng);
 if(full){
  CHECK(!rc&&f.world.pc34NativeTimelineFault&&!remote&&!smoke&&f.world.timeline.count==3&&
   remoteGroup.next!=THING_NONE&&f.world.creatureAICount==1&&remoteRawGroup[5]==0);
  /* DUNGEON.C F0164:1919-1920 clears the unlinked C04.Next to END.
   * Slot/type/ACTIVE alias/word14 remain unchanged at this source prefix. */
  CHECK(remoteGroup.next==THING_ENDOFLIST&&read_u16(remoteRawGroup)==THING_ENDOFLIST);
  CHECK(!memcmp(nonHealth+2,remoteRawGroup+2,4)&&!memcmp(nonHealth+6,remoteRawGroup+14,2));
  CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,c37Slot,&source,&payload)&&
   !memcmp(&source,&beforeC37,sizeof(source))&&!memcmp(&payload,&beforePayload37,sizeof(payload)));
  CHECK(f.world.timeline.nativePool.firstUnusedIndex==DM1_EVENT_FREE_SLOT_END&&
   f.world.timeline.nativePool.timeline[0]==1&&f.world.timeline.nativePool.timeline[1]==0&&
   f.world.timeline.nativePool.timeline[2]==2);
  CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,2,&source,&payload)&&source.type==25&&source.map_time==101);
 }else CHECK(rc&&!f.world.pc34NativeTimelineFault&&remote==1&&smoke==1&&remoteGroup.next==THING_NONE&&f.world.creatureAICount==0);
 /* The actual group is unlinked before sensor publication, in both cases. */
 {unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,0,0,0);int steps=0;
  while(thing!=THING_ENDOFLIST){CHECK(thing!=THING_NONE&&steps++<16384&&THING_GET_TYPE(thing)!=4);thing=F0512_DUNGEON_GetThingNext_Compat(&f.things,thing);}
 }
 F0883_WORLD_Free_Compat(&f.world);return 0;
}
int main(int argc,char** argv)
{
 const char* select=argc>1?argv[1]:"all";
 if(strcmp(select,"direct")&&strcmp(select,"shared")&&strcmp(select,"all"))return 2;
 if(strcmp(select,"shared")){
  CHECK(!remote_case(0,0));CHECK(!remote_case(1,0));CHECK(!remote_case(1,1));
 }
 if(strcmp(select,"direct")){CHECK(!scorpion_burst_case(0));CHECK(!scorpion_burst_case(1));}
 puts("PASS actual F0189 health-only publication and F0190 sensor fatal prefix; constructed public source component");return 0;
}
