/* Native source C14 -> surviving C04 -> CM2 -> C15/C25 regression.
 * Constructed source-shaped fixture; no observation or campaign dependency. */
#define main cm2_publication_existing_birth_main
#include "test_dm1_native_projectile_birth_pc34_compat.c"
#undef main
#include "dm1_v1_projectile_impact_attack_f0216_pc34_compat.h"
#include "csb_v1_projectile_speed_pc34_compat.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
static DM1RuntimeContext_Compat source_context(void)
{
 DM1RuntimeContext_Compat context;memset(&context,0,sizeof(context));
 context.projectileSourceProfileBound=1;context.projectileSourceProfile=DM1_F0216_SOURCE_PC34;
 return context;
}
static int advance_fixture_clock(unsigned tick)
{
 if(tick<f.world.timeline.nowTick||!F0724_TIMELINE_Tick_Compat(&f.world.timeline,tick-f.world.timeline.nowTick))return 0;
 f.world.gameTick=tick;return 1;
}

static struct DungeonExplosion_Compat observedC15[3];
static unsigned char observedRaw15[12],observedRawGroup[16];
static struct DungeonGroup_Compat observedGroup;
static void obs_word(unsigned char* p,unsigned v){p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);}
static int prepare_target(int count, int native, int offParty)
{
 if(!init_fixture(32,3))return 0;
 if(!native&&!F0720_TIMELINE_Init_Compat(&f.world.timeline,100))return 0;
 /* Two actual source maps allow the off-party union control. */
 static struct DungeonMapDesc_Compat maps[2];
 static struct DungeonMapTiles_Compat tiles[2];
 static unsigned char otherSquares[4];
 static unsigned short columns[4],heads[8];
 maps[0]=maps[1]=f.map;tiles[0]=tiles[1]=f.tiles;
 memset(columns,0,sizeof(columns));
 for(int i=0;i<8;i++)heads[i]=THING_NONE;
 memset(otherSquares,DUNGEON_ELEMENT_CORRIDOR<<5,sizeof(otherSquares));
 tiles[1].squareData=otherSquares;
 f.dungeon.maps=maps;f.dungeon.tiles=tiles;f.dungeon.header.mapCount=2;
 f.dungeon.columnsCumulativeSquareFirstThingCount=columns;f.dungeon.dungeonColumnCount=4;
 f.dungeon.header.squareFirstThingCount=f.things.squareFirstThingCount=8;
 f.things.squareFirstThings=heads;
 f.world.partyMapIndex=f.world.party.mapIndex=offParty?1:0;
 memset(observedC15,0,sizeof(observedC15));memset(observedRaw15,0xff,sizeof(observedRaw15));
 for(int i=0;i<3;i++){observedC15[i].next=THING_NONE;observedC15[i].type=127;
  observedC15[i].centered=1;observedC15[i].attack=255;}
 f.things.explosions=observedC15;f.things.rawThingData[15]=observedRaw15;
 f.things.explosionCount=f.things.thingCounts[15]=f.dungeon.header.thingCounts[15]=3;
 f.world.party.mapY=1;
 if(count) {
  memset(&observedGroup,0,sizeof(observedGroup));memset(observedRawGroup,0,16);
  observedGroup.next=observedGroup.slot=THING_ENDOFLIST;observedGroup.creatureType=15;
  observedGroup.cells=count==4?0xe4:0xff;observedGroup.count=(unsigned char)(count-1);
  for(int i=0;i<count;i++)observedGroup.health[i]=500;
  obs_word(observedRawGroup,THING_ENDOFLIST);obs_word(observedRawGroup+2,THING_ENDOFLIST);
  observedRawGroup[4]=15;observedRawGroup[5]=observedGroup.cells;
  for(int i=0;i<4;i++)obs_word(observedRawGroup+6+2*i,observedGroup.health[i]);
  obs_word(observedRawGroup+14,(unsigned)(count-1)<<5);
  f.things.groups=&observedGroup;f.things.rawThingData[4]=observedRawGroup;
  f.things.groupCount=f.things.thingCounts[4]=f.dungeon.header.thingCounts[4]=1;
  if(!F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,
    THING_TYPE_GROUP<<10,THING_ENDOFLIST,0,0,0))return 0;
  /* A party-map C04 needs its actual source ACTIVE owner. Keep its only
   * non-party neighbor blocked so the genuine C37 cannot move the target. */
  maps[0].creatureTypeCount=maps[1].creatureTypeCount=1;
  maps[0].allowedCreatureTypes[0]=maps[1].allowedCreatureTypes[0]=15;
  f.squares[2]=(unsigned char)(DUNGEON_ELEMENT_WALL<<5);
  struct TickResult_Compat startup;memset(&startup,0,sizeof(startup));
  if(!F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world)||
     F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world,&startup)!=(offParty?0:1))return 0;
  /* Explicit constructor-boundary postcondition, as in the C04 allocator
   * fixture: F0183/F0195 raw ACTIVE-index projection remains unwired.
   * Byte5 is the party-map ACTIVE union, not the packed cells kept in the
   * actual ACTIVE record. This does not claim that constructor is integrated. */
  if(!offParty) {
   if(f.world.creatureAICount!=1||f.world.creatureAI[0].reserved0!=0||
      !f.world.pc34ActiveGroupSourceSlotValid[0])return 0;
   if(native)observedRawGroup[5]=(unsigned char)f.world.pc34ActiveGroupSourceSlot[0];
   /* Keep the genuine bootstrap C37 out of this isolated impact phase.
    * This constructed fixture reschedules that actual owner, not its result. */
   if(native) {
    struct DM1_Event_V1 source;struct TimelineEvent_Compat payload;
    if(!F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,0,&source,&payload))return 0;
    source.map_time=DM1_MAP_TIME_MAKE(0,200);payload.fireAtTick=200;
    if(!F0737_TIMELINE_NativeUpdateSlot_Compat(&f.world.timeline,0,&source,&payload,1))return 0;
   } else f.world.timeline.events[0].fireAtTick=200;
  } else if(f.world.creatureAICount)return 0;
 }
 return 1;
}

static int actual_surviving_hit(int native,int offParty,uint32_t* rng)
{
 struct ProjectileCreateInput_Compat launch;int owner=-1;
 DM1RuntimeContext_Compat context=source_context();struct TickResult_Compat result;
 int c25=0,c30=0,c37=0,flightPhysical;
 struct DM1_Event_V1 bootstrapSource;struct TimelineEvent_Compat bootstrapPayload;
 unsigned char unrelatedRaw[16];
 unsigned char expectedByte5;
 CHECK(prepare_target(1,native,offParty));
 expectedByte5=observedRawGroup[5];
 memcpy(unrelatedRaw,&f.rawC14[1][0],sizeof(unrelatedRaw));
 memset(&bootstrapSource,0,sizeof(bootstrapSource));memset(&bootstrapPayload,0,sizeof(bootstrapPayload));
 if(native&&!offParty) {
  bootstrapSource=f.world.timeline.nativePool.events[0];bootstrapPayload=f.world.timeline.events[0];
 }
 make_launch(&launch,0,0);launch.subtype=PROJECTILE_SUBTYPE_FIREBALL;
 launch.associatedThing=0xff80;launch.attackTypeCode=COMBAT_ATTACK_FIRE;
 CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&launch,&owner)&&owner==0);
 flightPhysical=f.c14[0].eventIndex;
 CHECK(observedGroup.next==(THING_TYPE_PROJECTILE<<10|1u<<14)&&
       read_u16(observedRawGroup)==observedGroup.next);
 CHECK(advance_fixture_clock(101));memset(&result,0,sizeof(result));
 int dispatched=F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context);
 if(dispatched<1||f.world.pc34NativeTimelineFault)
  fprintf(stderr,"impact native%d offparty%d dispatch%d fault%d HP%u rawHP%u byte5%u queue%d\n",
   native,offParty,dispatched,f.world.pc34NativeTimelineFault,observedGroup.health[0],
   read_u16(observedRawGroup+6),observedRawGroup[5],f.world.timeline.count);
 CHECK(dispatched>=1&&!f.world.pc34NativeTimelineFault);
 CHECK(!memcmp(unrelatedRaw,&f.rawC14[1][0],sizeof(unrelatedRaw)));
 if(native&&!offParty)CHECK(!memcmp(&bootstrapSource,&f.world.timeline.nativePool.events[0],sizeof(bootstrapSource))&&
  !memcmp(&bootstrapPayload,&f.world.timeline.events[0],sizeof(bootstrapPayload)));
 CHECK(observedGroup.health[0]>0&&observedGroup.health[0]<497&&
       read_u16(observedRawGroup+6)==observedGroup.health[0]);
 CHECK(observedRawGroup[5]==expectedByte5);
 if(native&&!offParty)CHECK(observedRawGroup[5]==f.world.pc34ActiveGroupSourceSlot[0]&&
   f.world.creatureAI[0].groupCells==observedGroup.cells);
 if(offParty)CHECK(f.world.creatureAICount==0&&observedRawGroup[5]==observedGroup.cells);
 CHECK(f.c14[0].next==THING_NONE&&read_u16(f.rawC14[0])==THING_NONE);
 if(native)CHECK(f.c14[0].eventIndex==flightPhysical);
 for(int i=0;i<(native?f.world.timeline.capacity:f.world.timeline.count);i++) {
  struct DM1_Event_V1 source;struct TimelineEvent_Compat payload;
  if(native) {
   if(!F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,i,&source,&payload))continue;
  } else payload=f.world.timeline.events[i];
  if(payload.kind==TIMELINE_EVENT_CREATURE_REACTION) {
   c30+=payload.aux2==30;c37+=payload.aux2==37;
   CHECK(payload.aux0==0&&payload.mapIndex==0&&payload.mapX==0&&payload.mapY==0);
   if(native) {
    struct DM1CreatureInfo_Compat info;
    CHECK(F0890d_ORCH_GetCreatureInfoForWorld_Compat(&f.world,15,&info));
    CHECK(source.type==payload.aux2&&source.priority==255-info.movementTicks);
    if(payload.aux2==30)CHECK(source.c_cell==0&&source.c_effect==0&&payload.aux3==0);
   }
  }
  if(payload.kind==TIMELINE_EVENT_EXPLOSION_ADVANCE) {
   c25++;CHECK(payload.fireAtTick==102&&payload.mapIndex==0&&payload.mapX==0&&payload.mapY==0);
   if(native)CHECK(source.type==25&&source.c_cell==0&&source.c_effect==(60|(1<<6)));
  }
 }
 CHECK(c25==1&&c30==(!offParty)&&c37==(!offParty));
 CHECK(observedGroup.next==((THING_TYPE_EXPLOSION<<10)|(1u<<14))&&
       read_u16(observedRawGroup)==observedGroup.next&&
       observedC15[0].next==THING_ENDOFLIST&&read_u16(observedRaw15)==THING_ENDOFLIST&&
       observedC15[0].type==0&&observedRaw15[2]==0&&observedC15[0].attack==72);
 CHECK(f.world.explosions.entries[0].sourceC15Fingerprint&&
       f.world.explosions.entries[0].reserved0&&
       f.world.explosions.entries[0].mapIndex==0&&f.world.explosions.entries[0].mapX==0&&
       f.world.explosions.entries[0].mapY==0);
 *rng=f.world.masterRng.seed;return 0;
}
/* Corrupted mapping is a constructed rejection-policy boundary, not a
 * genuine allocation. Reach actual source damage, then require this local
 * publisher never manufactures an ACTIVE index from a host-row fallback.
 * Existing dispatcher/fault policy is deliberately not changed here. */
static int invalid_source_slot_does_not_invent_alias(int invalidSlot)
{
 struct ProjectileCreateInput_Compat launch;struct TickResult_Compat result={0};
 DM1RuntimeContext_Compat context=source_context();int projectile=-1;
 CHECK(prepare_target(1,1,0));
 CHECK(f.world.pc34ActiveGroupSourceSlotValid[0]==1&&
       f.world.pc34ActiveGroupSourceSlot[0]==0&&observedRawGroup[5]==0&&observedGroup.cells==255);
 f.world.pc34ActiveGroupSourceSlot[0]=invalidSlot;
 make_launch(&launch,0,0);launch.subtype=PROJECTILE_SUBTYPE_FIREBALL;
 launch.associatedThing=0xff80;launch.attackTypeCode=COMBAT_ATTACK_FIRE;
 CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&launch,&projectile)&&projectile==0);
 CHECK(advance_fixture_clock(101));
 (void)F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context);
 CHECK(observedGroup.health[0]>0&&observedGroup.health[0]<500&&
       read_u16(observedRawGroup+6)==observedGroup.health[0]);
 if(observedRawGroup[5]!=observedGroup.cells||observedRawGroup[5]==0)
  fprintf(stderr,"invalid source slot%d produced byte5%u cells%u HP%u fault%d\n",
   invalidSlot,observedRawGroup[5],observedGroup.cells,observedGroup.health[0],f.world.pc34NativeTimelineFault);
 CHECK(observedRawGroup[5]==observedGroup.cells&&observedRawGroup[5]!=0);
 CHECK(f.world.creatureAICount==1&&f.world.creatureAI[0].reserved0==0&&
       f.world.pc34ActiveGroupSourceSlotValid[0]==1&&
       f.world.pc34ActiveGroupSourceSlot[0]==invalidSlot);
 return 0;
}
int main(void)
{
 uint32_t nativeRng,compactRng,offPartyRng;
 CHECK(!actual_surviving_hit(1,0,&nativeRng));
 CHECK(!actual_surviving_hit(0,0,&compactRng));
 CHECK(!actual_surviving_hit(1,1,&offPartyRng));
 /* Native CM2 may use its source-specific behavior RNG. Each control still
  * executes real production; no hidden post-hit repairs or observer state. */
 CHECK(nativeRng&&compactRng&&offPartyRng);
 CHECK(!invalid_source_slot_does_not_invent_alias(-1));
 CHECK(!invalid_source_slot_does_not_invent_alias(DM1_PC34_ACTIVE_GROUP_CAPACITY));
 puts("PASS source projectile HP publication before CM2 and C04 ACTIVE union");return 0;
}
