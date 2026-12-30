/* Constructed public63e source inputs, not original-media/native boot.
 * EN-PC34 gives a clear effect priority 3 (MOVESENS.C F0268:1020-1029). */
#define main remote_square_existing_birth_main
#include "test_dm1_native_projectile_birth_pc34_compat.c"
#undef main
#include "dm1_v1_sensor_trigger_pc34_compat.h"
#include "dm1_v1_resident_tp_fixture.h"
static struct DungeonGroup_Compat remoteGroup;
static unsigned char remoteRawGroup[16];
static struct DungeonSensor_Compat remoteSensor;
static unsigned char remoteRawSensor[8];
static struct DungeonExplosion_Compat cutC15[4];
static unsigned char cutRawC15[16];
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
 memset(cutC15,0,sizeof(cutC15));memset(cutRawC15,255,sizeof(cutRawC15));
 for(int n=0;n<4;n++){cutC15[n].next=THING_NONE;cutC15[n].type=127;cutC15[n].centered=1;cutC15[n].attack=255;}
 f.things.explosions=cutC15;f.things.explosionCount=f.things.thingCounts[15]=f.dungeon.header.thingCounts[15]=4;
 f.things.rawThingData[15]=cutRawC15;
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
  /* Real F0195/F0183 publishes the source union; this fixture does not
   * install the expected byte after admission. Packed typed Cells survive. */
  CHECK(remoteRawGroup[5]==f.world.pc34ActiveGroupSourceSlot[0]&&
        remoteGroup.cells==255&&f.world.creatureAI[0].groupCells==255);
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
 struct TickResult_Compat result={0};int c14Slot,c37Slot=-1,count=0,rc;unsigned seed;unsigned char sourceAlias;
 CHECK(!remote_fixture(native,full,0));
 sourceAlias=remoteRawGroup[5];
 c14=f.c14[0];live=f.world.projectiles.entries[0];memcpy(raw14,f.rawC14[0],8);
 c14Slot=c14.eventIndex;before=f.world.timeline;seed=f.world.masterRng.seed;
 if(native){
  CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,c14Slot,&c14Event,&c14Payload));
  for(int n=0;n<f.world.timeline.capacity;n++)if(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,n,&source,&payload)&&source.type==37){c37Slot=n;c37Event=source;c37Payload=payload;}
  CHECK(c37Slot>=0);
 }
 rc=F0189_ORCH_DeleteGroup_Compat(&f.world,0,0,0,&result);
 /* Source F0189 retains the admitted byte5 even after C04.Next is free. */
 if(native)CHECK(sourceAlias==0&&remoteRawGroup[5]==sourceAlias);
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
    payload.cell==0&&payload.aux1==DM1_EFFECT_CLEAR&&payload.aux4==3);
   if(native)CHECK(source.type==DM1_EVENT_CORRIDOR&&source.map_time==115&&source.priority==3&&
    source.b_mapX==0&&source.b_mapY==1&&source.c_cell==0&&source.c_effect==DM1_EFFECT_CLEAR);
   count++;
  }
  CHECK(count==1&&f.world.timeline.count==2);
 }
 F0883_WORLD_Free_Compat(&f.world);return 0;
}

/* MOVESENS.C F0276:1771-1793 requests sound, calls F0272, then advances
 * to the next sensor and finally F0271. F0272:1191-1207 disables OnceOnly
 * before F0270/F0268; F0270:1091-1097 awards local10 XP immediately.
 * TIMELINE.C MEDIA720_I34E branch:623-637 stops at F0238 queue-full:635.
 * A local XP/sound prefix, remote failure, then local rotation must retain
 * that prefix but neither visit the final sensor nor rotate the list.
 * Constructed source fixture; no original-media/native-boot claim. */
static int sensor_cut_case(int full,int burst)
{
 static struct DungeonSensor_Compat sensors[3];
 static unsigned char raw[3][8];
 static struct TimelineQueue_Compat before;
 struct TickResult_Compat result={0};
 struct ExplosionCreateInput_Compat input={0};
 unsigned char lastRaw[8];struct DungeonSensor_Compat last;
 struct DungeonProjectile_Compat c14;struct ProjectileInstance_Compat live;
 unsigned char raw14[8];int rc,sounds=0,remote=0;
 CHECK(!remote_fixture(1,full,burst));
 /* PREINPUT native floor chain: C04 -> XP -> remote -> rotation. */
 CHECK(F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,0,0,0)==(4<<10)&&
  remoteGroup.next==(3<<10));
 memset(sensors,0,sizeof(sensors));memset(raw,0,sizeof(raw));
 for(int n=0;n<3;n++){
  sensors[n]=remoteSensor;sensors[n].next=n<2?(unsigned short)((3<<10)|(n+1)):THING_ENDOFLIST;
  sensors[n].localEffect=n!=1;sensors[n].audible=n!=2;
  sensors[n].localMultiple=n==0?DM1_EFFECT_ADD_300XP_STEAL_SKILL:n==2?DM1_EFFECT_TOGGLE:128;
  rw(raw[n],sensors[n].next);rw(raw[n]+2,DM1_SENSOR_FLOOR_CREATURE);
  rw(raw[n]+4,(1u<<2)|(DM1_EFFECT_HOLD<<3)|(sensors[n].audible<<6)|(15u<<7)|(sensors[n].localEffect<<11));
  rw(raw[n]+6,sensors[n].localEffect?(unsigned)sensors[n].localMultiple<<4:1u<<11);
 }
 f.things.sensors=sensors;f.things.sensorCount=f.things.thingCounts[3]=f.dungeon.header.thingCounts[3]=3;
 f.things.rawThingData[3]=&raw[0][0];
 f.map.difficulty=1;f.world.lifecycle.lastCreatureAttackTime=0;
 CHECK(!f.world.lifecycle.champions[0].skills20[LIFECYCLE_SKILL_STEAL].experience&&
  !f.world.lifecycle.champions[0].skills20[LIFECYCLE_SKILL_NINJA].experience);
 last=sensors[2];memcpy(lastRaw,raw[2],8);
 /* F0213 links first-free C15 slot0/cell0 (0x3c00) before F0190.
  * This source-predicted prior link changes only the last sensor Next. */
 if(burst){last.next=15<<10;rw(lastRaw,15<<10);}
 before=f.world.timeline;
 c14=f.c14[0];live=f.world.projectiles.entries[0];memcpy(raw14,f.rawC14[0],8);
 if(burst){
  /* Existing source explosion kernel enters F0191 -> F0190 -> F0267;
   * its actual C25 fills the third native slot before the fatal sensor. */
  input.explosionType=C000_EXPLOSION_FIREBALL;input.attack=255;
  input.mapIndex=input.mapX=input.mapY=0;input.currentTick=100;input.centered=1;
  input.ownerKind=PROJECTILE_OWNER_CHAMPION;input.ownerIndex=0;input.creatorProjectileSlot=-1;
  rc=F0887_ORCH_CreateSourceExplosion_Compat(&f.world,&input,0);
 }else rc=F0189_ORCH_DeleteGroup_Compat(&f.world,0,0,0,&result);
 CHECK(!remoteGroup.health[0]&&!read_u16(remoteRawGroup+6));
 CHECK(sensors[0].sensorType==DM1_SENSOR_DISABLED&&sensors[1].sensorType==DM1_SENSOR_DISABLED&&
  !(read_u16(raw[0]+2)&127u)&&!(read_u16(raw[1]+2)&127u));
 /* F0269 offers300 to the sole living hero. CHAMPION.C F0304:866-885
  * halves it: at T100, lastAttack0 < (uint32)(100-150) is true by source
  * unsigned wrap; recent0 > (100-25) is false. Exact permanent XP is150. */
 fprintf(stderr,"SENSOR_CUT actual full%d burst%d Steal%ld Ninja%ld projection%lu T%u lastAttack%u\n",
  full,burst,(long)f.world.lifecycle.champions[0].skills20[LIFECYCLE_SKILL_STEAL].experience,
  (long)f.world.lifecycle.champions[0].skills20[LIFECYCLE_SKILL_NINJA].experience,
  f.world.party.champions[0].skillExperience[LIFECYCLE_SKILL_NINJA],
  f.world.gameTick,f.world.lifecycle.lastCreatureAttackTime);
 CHECK(f.world.gameTick==100&&f.world.lifecycle.lastCreatureAttackTime==0&&
  f.world.lifecycle.champions[0].skills20[LIFECYCLE_SKILL_STEAL].experience==150&&
  f.world.lifecycle.champions[0].skills20[LIFECYCLE_SKILL_NINJA].experience==150&&
  f.world.party.champions[0].skillExperience[LIFECYCLE_SKILL_NINJA]==150);
 for(int i=0;i<result.emissionCount;i++)sounds+=result.emissions[i].kind==EMIT_SOUND_REQUEST&&
  result.emissions[i].payload[0]==DM1_SND_SWITCH;
 /* The public direct-explosion API has no TickResult output. F0189
  * observes both source sounds; F0190 independently observes live XP. */
 if(!burst)CHECK(sounds==2);
 CHECK(!memcmp(&c14,&f.c14[0],sizeof(c14))&&!memcmp(raw14,f.rawC14[0],8)&&
  !memcmp(&live,&f.world.projectiles.entries[0],sizeof(live)));
 for(int n=0;n<f.world.timeline.capacity;n++){
  struct DM1_Event_V1 source;struct TimelineEvent_Compat payload;
  if(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,n,&source,&payload)&&source.type==DM1_EVENT_CORRIDOR)remote++;
 }
 if(full){
  CHECK(!rc&&f.world.pc34NativeTimelineFault&&!remote&&remoteGroup.next!=THING_NONE&&f.world.creatureAICount==1);
  CHECK(!memcmp(&last,&sensors[2],sizeof(last))&&!memcmp(lastRaw,raw[2],8));
  CHECK(F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,0,0,0)==(3<<10)&&
   sensors[0].next==((3<<10)|1)&&sensors[1].next==((3<<10)|2)&&sensors[2].next==(burst?(15<<10):THING_ENDOFLIST));
  if(!burst)CHECK(!memcmp(&before,&f.world.timeline,sizeof(before)));
  else CHECK(f.world.timeline.count==3);
 }else{
  CHECK(rc&&!f.world.pc34NativeTimelineFault&&remote==1&&remoteGroup.next==THING_NONE&&f.world.creatureAICount==0);
  CHECK(sensors[2].sensorType==DM1_SENSOR_DISABLED&&!(read_u16(raw[2]+2)&127u));
  /* F0271 rotates exactly once after the complete successful sensor pass. */
  CHECK(F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,0,0,0)==((3<<10)|1)&&
   sensors[1].next==((3<<10)|2)&&sensors[2].next==(3<<10)&&sensors[0].next==(burst?(15<<10):THING_ENDOFLIST));
 }
 F0883_WORLD_Free_Compat(&f.world);return 0;
}


/* GROUP.C F0183:434-438 stores packed Cells in ACTIVE_GROUP and puts its
 * source index in C04 byte5; F0184:473 restores Cells on removal. F0180:
 * 328-338 resets FLEE and writes the full source group without losing that
 * union. NEWMAP.C F0003 commits the outgoing/incoming map ownership.
 * Reuse the existing two-map fixture; no post-admission raw repair. */
static int active_alias_map_cycle_case(void)
{
 static ResidentTpFixture cycle;
 struct TickResult_Compat result={0};
 CHECK(rt_init(&cycle,0));
 /* Declared preinput off-map representation and genuine F0180 reset case. */
 cycle.world.party.mapX=cycle.world.party.mapY=0;
 cycle.groups[0].behavior=DM1_BEHAVIOR_FLEE;
 rt_group_raw(&cycle,0);
 CHECK(cycle.rawGroups[5]==255&&cycle.groups[0].cells==255);
 CHECK(F0730_TIMELINE_InitNativePC34_Compat(&cycle.world.timeline,100,8));
 CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&cycle.world));
 CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&cycle.world,&result)==1);
 CHECK(cycle.world.creatureAICount==1&&cycle.world.pc34ActiveGroupSourceSlotValid[0]&&
  cycle.world.pc34ActiveGroupSourceSlot[0]==0&&cycle.rawGroups[5]==0&&
  cycle.groups[0].cells==255&&cycle.world.creatureAI[0].groupCells==255);
 CHECK(cycle.groups[0].behavior==DM1_BEHAVIOR_WANDER&&
  (rt_read(cycle.rawGroups+14)&15u)==DM1_BEHAVIOR_WANDER&&
  cycle.world.creatureAI[0].stateKind==AI_STATE_WANDER);
 CHECK(F0003_WORLD_TransitionPartyMapWithResult_Compat(&cycle.world,1,&result));
 CHECK(cycle.world.partyMapIndex==1&&cycle.world.party.mapIndex==1&&
  cycle.world.creatureAICount==0&&cycle.rawGroups[5]==255&&cycle.groups[0].cells==255);
 CHECK(F0003_WORLD_TransitionPartyMapWithResult_Compat(&cycle.world,0,&result));
 CHECK(cycle.world.partyMapIndex==0&&cycle.world.party.mapIndex==0&&
  cycle.world.creatureAICount==1&&cycle.world.pc34ActiveGroupSourceSlotValid[0]&&
  cycle.world.pc34ActiveGroupSourceSlot[0]==0&&cycle.rawGroups[5]==0&&
  cycle.groups[0].cells==255&&cycle.world.creatureAI[0].groupCells==255);
 CHECK(cycle.groups[0].health[0]==100&&rt_read(cycle.rawGroups+6)==100&&
  rt_read(cycle.rawGroups)==cycle.groups[0].next&&rt_read(cycle.rawGroups+2)==THING_ENDOFLIST&&
  cycle.rawGroups[4]==CREATURE_TYPE_WIZARD_EYE&&
  cycle.world.gameTick==100&&!cycle.world.pc34NativeTimelineFault);
 F0883_WORLD_Free_Compat(&cycle.world);return 0;
}

/* Constructed native C37 owner regression; no original-media run claim.
 * F0183/F0179 admission and F0180 create C37; F0230/F0064 creates a
 * genuine same-time C20. F0234 orders C37 before C20, freeing exactly one
 * slot. F0270 XP and one F0268 remote succeed before the distinct arrival
 * remote hits F0238 fatal. Physical unlink/restore gap B is not an oracle. */
static int prefix_switches, prefix_bad_sound;
static int prefix_sound(void *user,struct GameWorld_Compat *world,
                        const DM1SourceSoundRequest_Compat *sound)
{
 if(user!=&f.world||world!=&f.world||sound->gameTick!=101||sound->mode!=1||
    sound->sourceMapIndex!=0) { prefix_bad_sound=1;return 0; }
 if(sound->soundIndex==DM1_SND_SWITCH){
  int x=prefix_switches<2?0:1;
  if(sound->sourceX!=x||sound->sourceY!=0||prefix_switches>=3)prefix_bad_sound=1;
  ++prefix_switches;
 }
 return !prefix_bad_sound;
}
static int reaction_xp_prefix_case(void)
{
 static struct DungeonSensor_Compat sensors[4];
 static unsigned char raw[4][8];
 struct Dm1SensorEditionPolicy_Compat policy;
 struct TickResult_Compat boot={0},result={0};
 DM1SourceSoundRuntime_Compat audio={&f.world,prefix_sound,NULL};
 DM1RuntimeContext_Compat context={0};
 struct DM1_Event_V1 c37={0},c20={0},source;
 struct TimelineEvent_Compat p20={0},payload;
 unsigned char untouched[8];int c37slot=-1,c20slot=-1,remote=0,reaction=0,rc;
 CHECK(init_fixture(2,3));
 CHECK(DM1_V1_SensorEditionPolicy_ResolveGraphicsMd5_Compat("fa6b1aa29e191418713bf2cda93d962e",&policy));
 f.dungeon.dm1SensorEditionPolicyBound=1;
 f.dungeon.dm1SensorFloorC005PartyTypeFix=policy.floorC005PartyTypeFix;
 f.dungeon.dm1SensorFloorC009Supported=policy.floorC009Supported;
 f.dungeon.dm1SensorFloorC009VersionLimit=policy.floorC009VersionLimit;
 f.dungeon.dm1SensorF0268PriorityByEffect=policy.f0268PriorityByEffect;
 f.map.difficulty=1;f.map.creatureTypeCount=1;f.map.allowedCreatureTypes[0]=12;
 /* All raw/typed declarations precede actual admission. Skeleton has no
  * SIDE_ATTACK, faces north away from diagonal party, and Ranges1013 has
  * zero smell. South is wall, west/north out of bounds; east is legal. */
 f.squares[1]=DUNGEON_ELEMENT_WALL<<5;
 memset(&remoteGroup,0,sizeof(remoteGroup));memset(remoteRawGroup,0,16);
 remoteGroup.next=remoteGroup.slot=THING_ENDOFLIST;remoteGroup.creatureType=12;
 remoteGroup.cells=255;remoteGroup.health[0]=100;
 rw(remoteRawGroup,THING_ENDOFLIST);rw(remoteRawGroup+2,THING_ENDOFLIST);
 remoteRawGroup[4]=12;remoteRawGroup[5]=255;rw(remoteRawGroup+6,100);
 f.things.groups=&remoteGroup;f.things.groupCount=f.things.thingCounts[4]=f.dungeon.header.thingCounts[4]=1;
 f.things.rawThingData[4]=remoteRawGroup;
 memset(sensors,0,sizeof(sensors));memset(raw,0,sizeof(raw));
 for(int n=0;n<4;n++){
  sensors[n].next=(n==0||n==2)?(unsigned short)((3<<10)|(n+1)):THING_ENDOFLIST;
  sensors[n].sensorType=DM1_SENSOR_FLOOR_CREATURE;sensors[n].onceOnly=1;
  sensors[n].effect=DM1_EFFECT_HOLD;sensors[n].value=12;
  sensors[n].localEffect=n==0||n==3;sensors[n].audible=n!=3;
  sensors[n].localMultiple=n==0?DM1_EFFECT_ADD_300XP_STEAL_SKILL:n==3?DM1_EFFECT_TOGGLE:128;
  sensors[n].targetMapX=n==1?1:0;sensors[n].targetMapY=n==1?1:0;
  rw(raw[n],sensors[n].next);rw(raw[n]+2,DM1_SENSOR_FLOOR_CREATURE);
  rw(raw[n]+4,(1u<<2)|(DM1_EFFECT_HOLD<<3)|(sensors[n].audible<<6)|(12u<<7)|(sensors[n].localEffect<<11));
  rw(raw[n]+6,sensors[n].localEffect?(unsigned)sensors[n].localMultiple<<4:
    ((unsigned)sensors[n].targetMapX<<6)|((unsigned)sensors[n].targetMapY<<11));
 }
 f.things.sensors=sensors;f.things.sensorCount=f.things.thingCounts[3]=f.dungeon.header.thingCounts[3]=4;
 f.things.rawThingData[3]=&raw[0][0];
 CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,4<<10,THING_ENDOFLIST,0,0,0));
 CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,3<<10,THING_ENDOFLIST,0,0,0));
 CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,(3<<10)|1,THING_ENDOFLIST,0,0,0));
 CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,(3<<10)|2,THING_ENDOFLIST,0,1,0));
 CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,(3<<10)|3,THING_ENDOFLIST,0,1,0));
 f.world.party.mapX=f.world.party.mapY=1;f.world.party.championCount=1;
 f.world.party.champions[0].hp.current=f.world.party.champions[0].hp.maximum=100;
 f.world.lifecycle.lastCreatureAttackTime=0;f.world.masterRng.seed=2;
 CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
 CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world,&boot)==1);
 /* Original F0179 draws horizontal/sign, vertical/sign, deadline: five
  * LCG draws from seed2. No diagnostic RNG call supplies this oracle. */
 CHECK(f.world.masterRng.seed==UINT32_C(0xed7e9539));
 CHECK(remoteRawGroup[5]==0&&remoteGroup.cells==255&&f.world.creatureAI[0].groupCells==255);
 CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&f.world,0));
 for(int n=0;n<2;n++){
  CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,n,&source,&payload));
  if(source.type==37){c37=source;c37slot=n;}
  if(source.type==20){c20=source;p20=payload;c20slot=n;}
 }
 CHECK(c37slot>=0&&c20slot>=0&&c37slot!=c20slot&&f.world.timeline.count==2);
 CHECK(c37.map_time==101&&c37.b_mapX==0&&c37.b_mapY==0&&c20.map_time==101);
 memcpy(untouched,raw[3],8);prefix_switches=prefix_bad_sound=0;
 context.sourceSoundRuntime=&audio;
 /* Advance to the genuine admitted deadline, then use actual dispatcher.
  * F0228 diagonal coin is draw6; WANDER gate draw7=1/start draw8=3.
  * W,N blocked then E open. F0183 lastMove=100-127 gives elapsed128. */
 CHECK(F0724_TIMELINE_Tick_Compat(&f.world.timeline,1));
 f.world.gameTick=101;
 rc=F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context);
 fprintf(stderr,"REACTION_XP_PREFIX rc%d fault%d Steal%ld sounds%d queue%d\n",rc,
  f.world.pc34NativeTimelineFault,(long)f.world.lifecycle.champions[0].skills20[LIFECYCLE_SKILL_STEAL].experience,
  prefix_switches,f.world.timeline.count);
 CHECK(rc==-1&&f.world.pc34NativeTimelineFault&&!prefix_bad_sound&&prefix_switches==3);
 CHECK(sensors[0].sensorType==DM1_SENSOR_DISABLED&&sensors[1].sensorType==DM1_SENSOR_DISABLED&&
       sensors[2].sensorType==DM1_SENSOR_DISABLED&&!memcmp(untouched,raw[3],8));
 CHECK(f.world.timeline.count==2);
 for(int n=0;n<2;n++){
  CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,n,&source,&payload));
  if(source.type==20)CHECK(n==c20slot&&!memcmp(&c20,&source,sizeof(c20))&&!memcmp(&p20,&payload,sizeof(p20)));
  else {CHECK(source.type==DM1_EVENT_CORRIDOR&&source.map_time==113&&source.b_mapX==1&&source.b_mapY==1&&
         source.c_effect==DM1_EFFECT_CLEAR&&n==c37slot);remote++;}
  reaction+=payload.kind==TIMELINE_EVENT_CREATURE_REACTION;
 }
 CHECK(remote==1&&!reaction); /* No failed remote or later C37 requeue. */
 /* MOVESENS F0269:300/one living hero. CHAMPION F0304: at T101,
  * lastAttack0 < uint32(101-150): halve300; difficulty1; 0>76 false.
  * Permanent Steal and its Ninja base must each gain150, exactly once. */
 CHECK(f.world.lifecycle.champions[0].skills20[LIFECYCLE_SKILL_STEAL].experience==150&&
       f.world.lifecycle.champions[0].skills20[LIFECYCLE_SKILL_NINJA].experience==150&&
       f.world.party.champions[0].skillExperience[LIFECYCLE_SKILL_NINJA]==150);
 /* Do not assert corrected destination ownership: Plan B's source restore
  * remains an independent known engine gap, identical in this paired test. */
 F0883_WORLD_Free_Compat(&f.world);return 0;
}

int main(void)
{
 CHECK(!reaction_xp_prefix_case());
 CHECK(!remote_case(0,0));CHECK(!remote_case(1,0));CHECK(!remote_case(1,1));
 CHECK(!active_alias_map_cycle_case());
 CHECK(!sensor_cut_case(0,0));CHECK(!sensor_cut_case(1,0));
 CHECK(!sensor_cut_case(0,1));CHECK(!sensor_cut_case(1,1));
 puts("PASS source remote C05 through real F0189; constructed public-layout component");return 0;
}
