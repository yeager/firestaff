/* Actual F0195/C14/C25/C24 history, then checked F0166/F0165(C04).
 * Synthetic source records; no original campaign or C65 claim. */
#include "dm1_v1_resident_tp_fixture.h"
static ResidentTpFixture f;
static unsigned char wide[12],raw15[12];
static unsigned short columns[15];
static struct DungeonExplosion_Compat c15[3];
static struct TickResult_Compat result;
static int source_equal(const struct DM1_Event_V1* a,const struct DM1_Event_V1* b)
{
 return a->map_time==b->map_time&&a->type==b->type&&a->priority==b->priority&&
  a->b_mapX==b->b_mapX&&a->b_mapY==b->b_mapY&&a->c_cell==b->c_cell&&a->c_effect==b->c_effect;
}
static int setup(void)
{
 RT_CHECK(rt_init(&f,0));
 memset(wide,DUNGEON_ELEMENT_CORRIDOR<<5,sizeof(wide));
 memset(columns,0,sizeof(columns));
 f.maps[0].width=12;f.maps[0].height=1;f.tiles[0].squareData=wide;f.tiles[0].squareCount=12;
 f.dungeon.columnsCumulativeSquareFirstThingCount=columns;f.dungeon.dungeonColumnCount=15;
 for(int i=12;i<15;i++)columns[i]=1;
 wide[11]|=DUNGEON_SQUARE_MASK_THING_LIST;f.heads[0]=THING_TYPE_GROUP<<10;
 f.tp.next=THING_NONE;rt_word(f.rawTp,THING_NONE);
 f.world.party.mapIndex=f.world.partyMapIndex=0;f.world.party.mapX=f.world.party.mapY=0;
 memset(raw15,0,sizeof(raw15));memset(c15,0,sizeof(c15));
 for(int i=0;i<3;i++){c15[i].next=THING_NONE;rt_word(raw15+4*i,THING_NONE);}
 f.things.explosions=c15;f.things.rawThingData[15]=raw15;
 f.things.explosionCount=f.things.thingCounts[15]=f.dungeon.header.thingCounts[15]=3;
 RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
 RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline,100,16));
 memset(&result,0,sizeof(result));
 RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world,&result)==1);
 RT_CHECK(f.world.creatureAICount==1&&F0884_ORCH_SourceInputBoundaryReady_Compat(&f.world));
 return 1;
}
static int fresh_and_transient(void)
{
 unsigned short thing;uint32_t hash;static struct GameWorld_Compat clone;
 static unsigned char wire[262144];int written;
 RT_CHECK(setup());
 f.things.groupCount=f.things.thingCounts[4]=f.dungeon.header.thingCounts[4]=2;
 memset(&f.groups[1],0xff,sizeof(f.groups[1]));memset(f.rawGroups+16,0xff,16);
 f.groups[1].next=THING_NONE;
 RT_CHECK(DM1_PC34_C04Allocate(&f.world,&thing,&result)==DM1_PC34_C04_ALLOCATION_UNUSED&&thing==0x1001);
 unsigned char expected[16]={0};rt_word(expected,THING_ENDOFLIST);
 RT_CHECK(!memcmp(f.rawGroups+16,expected,16)&&f.groups[1].next==THING_ENDOFLIST&&
  !f.groups[1].slot&&!f.groups[1].health[0]&&f.world.pc34C04Allocation.active);
 RT_CHECK(!F0884_ORCH_SourceInputBoundaryReady_Compat(&f.world)&&!F0891_ORCH_WorldHash_Compat(&f.world,&hash)&&
  !F0897_WORLD_Serialize_Compat(&f.world,wire,sizeof(wire),&written));
 clone=f.world;memset(&clone.pc34C04Allocation,0,sizeof(clone.pc34C04Allocation));
 RT_CHECK(!F0884_ORCH_SourceInputBoundaryReady_Compat(&clone)&&!F0891_ORCH_WorldHash_Compat(&clone,&hash));
 RT_CHECK(DM1_PC34_C04CancelAllocation(&f.world,thing)&&f.groups[1].next==THING_NONE&&
  !f.world.pc34C04Allocation.active&&F0884_ORCH_SourceInputBoundaryReady_Compat(&f.world));
 /* Complete only after source-shaped initialization and a real floor link;
  * this proves the allocator boundary, not the future F0185 constructor. */
 RT_CHECK(DM1_PC34_C04Allocate(&f.world,&thing,&result)==DM1_PC34_C04_ALLOCATION_UNUSED);
 f.groups[1].slot=THING_ENDOFLIST;f.groups[1].creatureType=CREATURE_TYPE_WIZARD_EYE;
 f.groups[1].cells=255;f.groups[1].health[0]=100;rt_group_raw(&f,1);
 RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,thing,THING_ENDOFLIST,1,2,2)&&
  DM1_PC34_C04CompleteAllocation(&f.world,thing,1,2,2)&&
  F0884_ORCH_SourceInputBoundaryReady_Compat(&f.world)&&F0891_ORCH_WorldHash_Compat(&f.world,&hash));
 return 1;
}
static int reclaim_preserves_other_families(void)
{
 struct DM1_Event_V1 c14Source={0},c25Source={0},source;struct TimelineEvent_Compat c14Event={0},c25Event={0},event;
 struct RngState_Compat rng;unsigned short thing;int physical,c14Physical=-1,c25Physical=-1,made;
 struct ExplosionInstance_Compat c25Live;struct ProjectileInstance_Compat c14Live;
 unsigned char rawC14[8];struct DM1ConsumedFluxcageEventPc34_Compat consumed;
 RT_CHECK(setup());
 for(int i=0;i<6;i++)RT_CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&f.world,0));
 RT_CHECK(rt_launch(&f)&&f.c14.eventIndex==7);
 for(int i=1;i<=6;i++)RT_CHECK(F0734_TIMELINE_NativeRemove_Compat(&f.world.timeline,i,NULL,NULL));
 RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,0,&source,&event));
 source.map_time=DM1_MAP_TIME_MAKE(0,300);event.fireAtTick=300;
 RT_CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(&f.world.timeline,0,&source,&event,1));
 RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,7,&source,&event));
 source.map_time=DM1_MAP_TIME_MAKE(1,300);event.fireAtTick=300;f.world.projectiles.entries[0].scheduledAtTick=300;
 RT_CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(&f.world.timeline,7,&source,&event,1));
 RT_CHECK(DM1_PC34_C24CreateFluxcage(&f.world,1,1,0,&made)&&made);
 f.world.gameWon=1;f.world.gameTick=200;
 RT_CHECK(F0724_TIMELINE_Tick_Compat(&f.world.timeline,100));memset(&result,0,sizeof(result));
 RT_CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result)==1);
 consumed=f.world.pc34ConsumedFluxcages[0];RT_CHECK(consumed.owner.active);
 struct ExplosionCreateInput_Compat input={0};input.explosionType=C040_EXPLOSION_SMOKE;
 input.attack=100;input.mapIndex=1;input.mapX=2;input.mapY=2;input.currentTick=200;
 input.ownerKind=input.ownerIndex=input.creatorProjectileSlot=-1;
 RT_CHECK(F0887_ORCH_CreateSourceExplosion_Compat(&f.world,&input,0));
 for(physical=0;physical<f.world.timeline.capacity;physical++) {
  if(!F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,physical,&source,&event))continue;
  if(source.type==48||source.type==49){c14Physical=physical;c14Source=source;c14Event=event;}
  if(source.type==25){c25Physical=physical;c25Source=source;c25Event=event;}
 }
 RT_CHECK(c14Physical==7&&c25Physical>=0&&c14Physical>f.world.timeline.count);
 c14Live=f.world.projectiles.entries[0];c25Live=f.world.explosions.entries[c25Event.aux0];
 memcpy(rawC14,f.rawC14,8);rng=f.world.masterRng;memset(&result,0,sizeof(result));
 RT_CHECK(DM1_PC34_C04Allocate(&f.world,&thing,&result)==DM1_PC34_C04_ALLOCATION_RECLAIMED&&thing==0x1000);
 RT_CHECK(f.world.creatureAICount==0&&f.world.pc34F0165DiscardState.last_discarded_map[4]==0&&
  f.world.partyMapIndex==0&&f.world.party.mapIndex==0&&!result.emissionCount&&
  !memcmp(&rng,&f.world.masterRng,sizeof(rng))&&rt_group_owners(&f,0,11,0)==0&&
  !memcmp(rawC14,f.rawC14,8)&&!memcmp(&c14Live,&f.world.projectiles.entries[0],sizeof(c14Live))&&
  !memcmp(&c25Live,&f.world.explosions.entries[c25Event.aux0],sizeof(c25Live))&&
  !memcmp(&consumed,&f.world.pc34ConsumedFluxcages[0],sizeof(consumed)));
 RT_CHECK(!F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,0,&source,&event));
 RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,c14Physical,&source,&event)&&
  source_equal(&source,&c14Source)&&!memcmp(&event,&c14Event,sizeof(event)));
 RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,c25Physical,&source,&event)&&
  source_equal(&source,&c25Source)&&!memcmp(&event,&c25Event,sizeof(event)));
 RT_CHECK(DM1_PC34_C04CancelAllocation(&f.world,thing)&&F0884_ORCH_SourceInputBoundaryReady_Compat(&f.world));
 return 1;
}
static int map_order_and_slot_protection(void)
{
 unsigned short thing;struct DungeonGroup_Compat original;
 RT_CHECK(setup());
 f.things.groupCount=f.things.thingCounts[4]=f.dungeon.header.thingCounts[4]=2;
 f.groups[1]=f.groups[0];f.groups[1].cells=255;rt_group_raw(&f,1);
 RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,0x1001,THING_ENDOFLIST,1,0,0));
 original=f.groups[0];
 RT_CHECK(DM1_PC34_C04Allocate(&f.world,&thing,&result)==DM1_PC34_C04_ALLOCATION_RECLAIMED&&thing==0x1001&&
  f.world.pc34F0165DiscardState.last_discarded_map[4]==1&&
  !memcmp(&original,&f.groups[0],sizeof(original))&&f.world.creatureAICount==1&&
  DM1_PC34_C04CancelAllocation(&f.world,thing));
 RT_CHECK(setup());
 /* A real possessed object excludes the group in both PC I34 editions;
  * mode -1 may not accidentally run death/fixed-drop behavior. */
 static struct DungeonWeapon_Compat weapon;static unsigned char rawWeapon[4];
 memset(&weapon,0,sizeof(weapon));memset(rawWeapon,0,sizeof(rawWeapon));
 weapon.next=THING_ENDOFLIST;weapon.type=30;rt_word(rawWeapon,THING_ENDOFLIST);rt_word(rawWeapon+2,30);
 f.things.weapons=&weapon;f.things.rawThingData[5]=rawWeapon;
 f.things.weaponCount=f.things.thingCounts[5]=f.dungeon.header.thingCounts[5]=1;
 f.groups[0].slot=0x1400;rt_word(f.rawGroups+2,0x1400);
 original=f.groups[0];struct RngState_Compat rng=f.world.masterRng;
 RT_CHECK(DM1_PC34_C04Allocate(&f.world,&thing,&result)==DM1_PC34_C04_ALLOCATION_EXHAUSTED&&
  !f.world.pc34NativeTimelineFault&&!memcmp(&original,&f.groups[0],sizeof(original))&&
  !memcmp(&rng,&f.world.masterRng,sizeof(rng))&&weapon.next==THING_ENDOFLIST);
 /* Before MEDIA720 (Atari ST, Amiga 2.0) the same group is thrown away and
  * the weapon stays on its square: one draw for the cell, no sound. */
 f.world.dm1MeleeEdition=DM1_MELEE_EDITION_ATARI_AMIGA2;
 f.world.pc34F0165DiscardState.last_discarded_map[4]=0;memset(&result,0,sizeof(result));
 (void)F0732_COMBAT_RngRandom_Compat(&rng,4);
 RT_CHECK(DM1_PC34_C04Allocate(&f.world,&thing,&result)==DM1_PC34_C04_ALLOCATION_RECLAIMED&&thing==0x1000&&
  !f.world.pc34NativeTimelineFault&&!result.emissionCount&&!memcmp(&rng,&f.world.masterRng,sizeof(rng))&&
  f.world.creatureAICount==0&&(f.heads[0]&0x3fff)==0x1400&&weapon.next==THING_ENDOFLIST&&
  DM1_PC34_C04CancelAllocation(&f.world,thing));
 return 1;
}
static int reserve_second(unsigned short* thing)
{
 RT_CHECK(setup());
 f.things.groupCount=f.things.thingCounts[4]=f.dungeon.header.thingCounts[4]=2;
 memset(&f.groups[1],0,sizeof(f.groups[1]));memset(f.rawGroups+16,0,16);
 f.groups[1].next=THING_NONE;rt_word(f.rawGroups+16,THING_NONE);
 RT_CHECK(DM1_PC34_C04Allocate(&f.world,thing,&result)==DM1_PC34_C04_ALLOCATION_UNUSED&&*thing==0x1001);
 return 1;
}
static void initialize_second(void)
{
 f.groups[1].slot=THING_ENDOFLIST;f.groups[1].creatureType=CREATURE_TYPE_WIZARD_EYE;
 f.groups[1].cells=255;f.groups[1].health[0]=100;rt_group_raw(&f,1);
}
static int invalid_reservation_boundaries(void)
{
 unsigned short thing;
 RT_CHECK(reserve_second(&thing));
 RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,thing,THING_ENDOFLIST,1,0,0));
 RT_CHECK(!DM1_PC34_C04CancelAllocation(&f.world,thing)&&f.world.pc34NativeTimelineFault&&
  f.groups[1].next==THING_ENDOFLIST&&rt_read(f.rawGroups+16)==THING_ENDOFLIST&&
  F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,1,0,0)==thing);
 RT_CHECK(reserve_second(&thing));f.groups[1].health[0]=1;
 RT_CHECK(!DM1_PC34_C04CancelAllocation(&f.world,thing)&&f.world.pc34NativeTimelineFault&&f.groups[1].health[0]==1);
 RT_CHECK(reserve_second(&thing));initialize_second();
 RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,thing,THING_ENDOFLIST,1,0,0)&&
  F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,thing,THING_ENDOFLIST,1,1,0));
 RT_CHECK(!DM1_PC34_C04CompleteAllocation(&f.world,thing,1,0,0)&&f.world.pc34NativeTimelineFault);
 RT_CHECK(reserve_second(&thing));initialize_second();
 RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,thing,THING_ENDOFLIST,1,0,0));
 f.world.creatureAI[1]=f.world.creatureAI[0];f.world.creatureAI[1].reserved0=1;f.world.creatureAICount=2;
 RT_CHECK(!DM1_PC34_C04CompleteAllocation(&f.world,thing,1,0,0)&&f.world.pc34NativeTimelineFault);
 RT_CHECK(reserve_second(&thing));initialize_second();
 RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,thing,THING_ENDOFLIST,0,10,0));
 RT_CHECK(!DM1_PC34_C04CompleteAllocation(&f.world,thing,0,10,0)&&f.world.pc34NativeTimelineFault);
 RT_CHECK(reserve_second(&thing));f.world.creatureAICount=GAMEWORLD_CREATURE_AI_CAPACITY+1;
 RT_CHECK(!DM1_PC34_C04CancelAllocation(&f.world,thing)&&f.world.pc34NativeTimelineFault);
 return 1;
}
/* The source constructor is not wired yet: initialization and raw byte5
 * are explicit constructor-boundary fixture writes, not an F0185 proof.
 * ACTIVE allocation, source-slot identity and C37 publication are actual
 * production F0195 history; no dispatch/current-event flag is invented. */
static int prepare_party_completion(unsigned short* thing,int* owner)
{
 RT_CHECK(reserve_second(thing));initialize_second();
 RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,*thing,THING_ENDOFLIST,0,10,0));
 memset(&result,0,sizeof(result));
 RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world,&result)==1);
 *owner=-1;
 for(int i=0;i<f.world.creatureAICount;i++)if(f.world.creatureAI[i].reserved0==1) {
  RT_CHECK(*owner<0);*owner=i;
 }
 RT_CHECK(*owner>=0&&*owner<f.world.pc34ActiveGroupSourceCount&&
  f.world.pc34ActiveGroupSourceSlotValid[*owner]&&f.world.pc34ActiveGroupSourceSlot[*owner]>=0&&
  f.world.pc34ActiveGroupSourceSlot[*owner]<DM1_PC34_ACTIVE_GROUP_CAPACITY);
 int events=0;
 for(int physical=0;physical<f.world.timeline.capacity;physical++) {
  struct DM1_Event_V1 source;struct TimelineEvent_Compat event;
  if(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,physical,&source,&event)&&
   source.type==DM1_EVENT_UPDATE_BEHAVIOR_GROUP&&source.b_mapX==10&&!source.b_mapY) {
   RT_CHECK(DM1_MAP_TIME_MAP(source.map_time)==0&&DM1_MAP_TIME_TIME(source.map_time)==101&&
    event.aux0==1&&event.aux2==DM1_EVENT_UPDATE_BEHAVIOR_GROUP);++events;
  }
 }
 RT_CHECK(events==1&&f.world.pc34C04Allocation.active&&!f.world.pc34NativeDispatchActive);
 f.rawGroups[21]=(unsigned char)f.world.pc34ActiveGroupSourceSlot[*owner];
 return 1;
}
static int party_completion_alias_and_active(void)
{
 unsigned short thing;int owner;uint32_t hash;
 RT_CHECK(prepare_party_completion(&thing,&owner));
 RT_CHECK(DM1_PC34_C04CompleteAllocation(&f.world,thing,0,10,0)&&
  !f.world.pc34C04Allocation.active&&!f.world.pc34NativeTimelineFault&&
  F0884_ORCH_SourceInputBoundaryReady_Compat(&f.world)&&F0891_ORCH_WorldHash_Compat(&f.world,&hash));
 RT_CHECK(prepare_party_completion(&thing,&owner));
 RT_CHECK(f.world.pc34ActiveGroupSourceSlot[owner]!=255);
 f.rawGroups[21]=255; /* Packed cells are not the source ACTIVE index. */
 RT_CHECK(!DM1_PC34_C04CompleteAllocation(&f.world,thing,0,10,0)&&
  f.world.pc34NativeTimelineFault&&f.world.pc34C04Allocation.active&&f.rawGroups[21]==255);
 RT_CHECK(prepare_party_completion(&thing,&owner));
 int duplicate=f.world.creatureAICount;
 RT_CHECK(duplicate<GAMEWORLD_CREATURE_AI_CAPACITY);
 f.world.creatureAI[duplicate]=f.world.creatureAI[owner];
 f.world.pc34ActiveGroupSourceSlot[duplicate]=f.world.pc34ActiveGroupSourceSlot[owner];
 f.world.pc34ActiveGroupSourceSlotValid[duplicate]=1;
 f.world.creatureAICount++;f.world.pc34ActiveGroupSourceCount=f.world.creatureAICount;
 RT_CHECK(!DM1_PC34_C04CompleteAllocation(&f.world,thing,0,10,0)&&
  f.world.pc34NativeTimelineFault&&f.world.pc34C04Allocation.active);
 return 1;
}
static int exhausted_and_fault(void)
{
 unsigned short thing;struct RngState_Compat rng;struct DungeonGroup_Compat before;
 RT_CHECK(setup());f.groups[0].doNotDiscard=1;rt_word(f.rawGroups+14,rt_read(f.rawGroups+14)|(1u<<10));
 before=f.groups[0];rng=f.world.masterRng;
 RT_CHECK(DM1_PC34_C04Allocate(&f.world,&thing,&result)==DM1_PC34_C04_ALLOCATION_EXHAUSTED&&
  thing==THING_NONE&&!f.world.pc34NativeTimelineFault&&!memcmp(&before,&f.groups[0],sizeof(before))&&
  !memcmp(&rng,&f.world.masterRng,sizeof(rng))&&!f.world.pc34C04Allocation.active);
 RT_CHECK(setup());f.rawGroups[6]^=1;
 RT_CHECK(DM1_PC34_C04Allocate(&f.world,&thing,&result)==DM1_PC34_C04_ALLOCATION_FAULT&&f.world.pc34NativeTimelineFault);
 return 1;
}
int main(void)
{
 if(!fresh_and_transient()||!reclaim_preserves_other_families()||!map_order_and_slot_protection()||!invalid_reservation_boundaries()||!party_completion_alias_and_active()||!exhausted_and_fault())return 1;
 puts("PASS native checked C04 source allocation/reclaim/refusal and transient ownership");return 0;
}
