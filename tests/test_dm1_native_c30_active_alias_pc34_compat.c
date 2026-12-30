/* Independent admission-only regression atop public2445. Actual paid Mon
 * creates C30 and compacts a source Worm. No observations, post-hit alias
 * repair or invented dispatch authority. Full C30 behavior remains separate. */
#define main native_c30_existing_birth_main
#include "test_dm1_native_projectile_birth_pc34_compat.c"
#undef main
#include "m11_game_view.h"
#include "dm1_v1_f0267_group_physical_pc34_compat.h"
#include "dm1_v1_projectile_impact_attack_f0216_pc34_compat.h"
#include "dm1_v1_group_los_direction_admission_pc34_compat.h"
#include "dm1_v1_c25_owner_receipt_pc34_compat.h"
static struct DungeonGroup_Compat thudGroup;
static unsigned char thudRawGroup[16];
static struct DungeonExplosion_Compat thudC15[4];
static unsigned char thudRaw15[16];
static struct DungeonJunk_Compat thudJunk[12];
static unsigned char thudRawJunk[48];
static struct DungeonWeapon_Compat thudWeapon;
static unsigned char thudRawWeapon[4];
static struct DungeonMapDesc_Compat thudMaps[2];
static struct DungeonMapTiles_Compat thudTiles[2];
static unsigned char thudSecondSquares[4];
static unsigned short thudColumns[4],thudHeads[8];
/* Separate long-prefix constructor inputs, never installed after a hit. */
static int prefix65_enabled;
static int prefix65_original_c37;
static struct DungeonSensor_Compat prefixSensors[65];
static unsigned char prefixRaw[65][8];
static void tw(unsigned char* p,unsigned v){p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);}
static DM1RuntimeContext_Compat thud_context(void)
{
 DM1RuntimeContext_Compat c;memset(&c,0,sizeof(c));
 c.projectileSourceProfileBound=1;c.projectileSourceProfile=DM1_F0216_SOURCE_PC34;return c;
}
static int phase(struct GameWorld_Compat* w,unsigned tick,struct TickResult_Compat* r)
{
 DM1RuntimeContext_Compat c=thud_context();
 if(tick<w->gameTick||!F0724_TIMELINE_Tick_Compat(&w->timeline,tick-w->timeline.nowTick))return -1;
 w->gameTick=tick;memset(r,0,sizeof(*r));
 return F0887_ORCH_DispatchTimelineEventsWithContext_Compat(w,r,&c);
}
static int postpone_c37(struct GameWorld_Compat* w,int native)
{
 int found=0;
 for(int n=0;n<(native?w->timeline.capacity:w->timeline.count);n++) {
  struct DM1_Event_V1 s;struct TimelineEvent_Compat p;
  if(native){if(!F0731_TIMELINE_NativeSlotLookup_Compat(&w->timeline,n,&s,&p))continue;}
  else p=w->timeline.events[n];
  if(p.kind==TIMELINE_EVENT_CREATURE_REACTION&&p.aux2==37) {
   p.fireAtTick=1000;
   if(native){s.map_time=DM1_MAP_TIME_MAKE(DM1_MAP_TIME_MAP(s.map_time),1000);
    if(!F0737_TIMELINE_NativeUpdateSlot_Compat(&w->timeline,n,&s,&p,1))return 0;}
   else w->timeline.events[n]=p;
   found++;
  }
 }
 return found==1;
}
static void hero_input(struct GameWorld_Compat* w)
{
 w->gameTick=100;w->partyMapIndex=w->party.mapIndex=0;
 w->party.mapX=0;w->party.mapY=1;w->party.direction=0;
 w->party.championCount=1;w->party.activeChampionIndex=0;
 struct ChampionState_Compat* h=&w->party.champions[0];h->present=1;
 h->hp.current=h->hp.maximum=999;h->mana.current=h->mana.maximum=200;
 h->stamina.current=h->stamina.maximum=500;h->food=h->water=-1;h->cell=h->direction=0;
 for(int n=0;n<CHAMPION_SLOT_COUNT;n++)h->inventory[n]=THING_NONE;
 for(int n=0;n<CHAMPION_ATTR_COUNT;n++)h->attributes[n]=100;
 for(int n=0;n<20;n++)w->lifecycle.champions[0].skills20[n].experience=10000000;
}
static int drop_fixture(struct GameWorld_Compat* w,int native,int partial,int weapon,int capacity,int offparty)
{
 struct TickResult_Compat boot={0};
 if(!init_fixture(capacity,3))return 0;
 memset(thudC15,0,sizeof(thudC15));memset(thudRaw15,255,sizeof(thudRaw15));
 for(int n=0;n<4;n++){thudC15[n].next=THING_NONE;thudC15[n].type=127;thudC15[n].centered=1;thudC15[n].attack=255;}
 f.things.explosions=thudC15;f.things.explosionCount=f.things.thingCounts[15]=f.dungeon.header.thingCounts[15]=4;
 f.things.rawThingData[15]=thudRaw15;
 memset(thudJunk,0,sizeof(thudJunk));memset(thudRawJunk,0,sizeof(thudRawJunk));
 for(int n=0;n<12;n++){thudJunk[n].next=THING_NONE;tw(thudRawJunk+4*n,THING_NONE);}
 f.things.junks=thudJunk;f.things.junkCount=f.things.thingCounts[10]=f.dungeon.header.thingCounts[10]=12;
 f.things.rawThingData[10]=thudRawJunk;
 memset(&thudWeapon,0,sizeof(thudWeapon));memset(thudRawWeapon,0,sizeof(thudRawWeapon));
 thudWeapon.next=THING_ENDOFLIST;thudWeapon.type=2;tw(thudRawWeapon,THING_ENDOFLIST);tw(thudRawWeapon+2,2);
 f.things.weapons=&thudWeapon;f.things.weaponCount=f.things.thingCounts[5]=f.dungeon.header.thingCounts[5]=1;f.things.rawThingData[5]=thudRawWeapon;
 memset(&thudGroup,0,sizeof(thudGroup));memset(thudRawGroup,0,sizeof(thudRawGroup));
 thudGroup.next=THING_ENDOFLIST;thudGroup.slot=weapon?(5<<10):THING_ENDOFLIST;
 thudGroup.creatureType=15;thudGroup.count=(unsigned char)(partial?1:0);thudGroup.cells=(unsigned char)(partial?14:255);
 thudGroup.health[0]=(unsigned short)(prefix65_enabled?500:partial?1:64);thudGroup.health[1]=(unsigned short)(partial?500:0);
 tw(thudRawGroup,thudGroup.next);tw(thudRawGroup+2,thudGroup.slot);thudRawGroup[4]=15;thudRawGroup[5]=thudGroup.cells;
 for(int n=0;n<4;n++)tw(thudRawGroup+6+2*n,thudGroup.health[n]);
 tw(thudRawGroup+14,partial?32:0);
 f.things.groups=&thudGroup;f.things.groupCount=f.things.thingCounts[4]=f.dungeon.header.thingCounts[4]=1;f.things.rawThingData[4]=thudRawGroup;
 f.map.creatureTypeCount=1;f.map.allowedCreatureTypes[0]=15;f.map.difficulty=1;
 f.squares[2]=(unsigned char)(DUNGEON_ELEMENT_WALL<<5);
 if(offparty){
  thudMaps[0]=thudMaps[1]=f.map;thudTiles[0]=thudTiles[1]=f.tiles;
  memcpy(thudSecondSquares,f.squares,4);thudTiles[1].squareData=thudSecondSquares;
  for(int n=0;n<8;n++)thudHeads[n]=THING_NONE;
  memset(thudColumns,0,sizeof(thudColumns));f.dungeon.maps=thudMaps;f.dungeon.tiles=thudTiles;
  f.dungeon.header.mapCount=2;f.dungeon.dungeonColumnCount=4;f.dungeon.columnsCumulativeSquareFirstThingCount=thudColumns;
  f.dungeon.header.squareFirstThingCount=f.things.squareFirstThingCount=8;f.things.squareFirstThings=thudHeads;
 }
 if(prefix65_enabled){
  /* PRE-INPUT, before C04 and actual loaded World/F0195. Source C000
   * disabled rows have no actions; the structural identities are genuine. */
  memset(prefixSensors,0,sizeof(prefixSensors));memset(prefixRaw,0,sizeof(prefixRaw));
  f.things.sensors=prefixSensors;f.things.sensorCount=f.things.thingCounts[3]=f.dungeon.header.thingCounts[3]=65;
  f.things.rawThingData[3]=&prefixRaw[0][0];
  for(int n=0;n<65;n++){
   prefixSensors[n].next=THING_NONE;tw(prefixRaw[n],THING_NONE);
   if(!F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,(unsigned short)((3<<10)|n),THING_ENDOFLIST,0,0,0))return 0;
  }
 }
 if(!F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,4<<10,THING_ENDOFLIST,offparty?1:0,0,0))return 0;
 memset(w,0,sizeof(*w));w->dungeon=&f.dungeon;w->things=&f.things;
 if(!F0881_WORLD_InitDefault_Compat(w,1))return 0;
 hero_input(w);
 if(!(native?F0730_TIMELINE_InitNativePC34_Compat(&w->timeline,100,capacity):F0720_TIMELINE_Init_Compat(&w->timeline,100)))return 0;
 if(!native&&!F0720b_TIMELINE_SetCapacity_Compat(&w->timeline,capacity))return 0;
 if(!F0196_DM1_GROUP_InitializeActiveGroups_Compat(w))return 0;
 if(!offparty){
  if(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(w,&boot)!=1||(!prefix65_original_c37&&!postpone_c37(w,native)))return 0;
  if(native){
   /* PRE-INPUT constructor boundary for the separately open F0183 rawalias
    * projection gap; no claim that this test fixes native first boot. */
   int a=-1;for(int n=0;n<w->creatureAICount;n++)if(w->creatureAI[n].reserved0==0)a=n;
   if(a<0||!w->pc34ActiveGroupSourceSlotValid[a])return 0;
   thudRawGroup[5]=(unsigned char)w->pc34ActiveGroupSourceSlot[a];
  }
 }
 return 1;
}
static void adopt(M11_GameViewState* v)
{
 M11_GameView_Init(v);v->active=1;v->world=f.world;v->world.ownsDungeon=0;
 v->sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;strcpy(v->sourceId,"dm1");strcpy(v->bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e");
}
static struct DM1_Event_V1 admittedSource;
static struct TimelineEvent_Compat admittedPayload;
static int active_row;
static int prepare_case(int native,int pop)
{
 static M11_GameViewState v;struct TickResult_Compat result;int ok=0;
 CHECK(drop_fixture(&f.world,native,1,0,32,0));adopt(&v);
#define PREP(c) do{if(!(c)){fprintf(stderr,"FAIL C30 constructor native%d line%d T%u fault%d\n",native,__LINE__,v.world.gameTick,v.world.pc34NativeTimelineFault);goto done;}}while(0)
 PREP(M11_GameView_OpenSpellPanel(&v)&&M11_GameView_EnterRune(&v,5)&&M11_GameView_EnterRune(&v,3)&&M11_GameView_EnterRune(&v,3)&&v.world.party.champions[0].mana.current==153);
 PREP(M11_GameView_CastSpell(&v)&&v.world.gameTick==101&&!v.world.pc34NativeTimelineFault);
 PREP(phase(&v.world,101,&result)>=1&&phase(&v.world,102,&result)>=1&&!v.world.pc34NativeTimelineFault);
 if(prefix65_enabled)PREP(thudGroup.count==1&&thudGroup.cells==14&&thudGroup.health[0]>0&&thudGroup.health[1]>0&&thudGroup.next!=THING_NONE);
 else PREP(thudGroup.count==0&&thudGroup.cells==15&&thudGroup.health[0]>0&&thudGroup.next!=THING_NONE);
 f.world=v.world;ok=1;
done:M11_GameView_Shutdown(&v);
#undef PREP
 CHECK(ok);
 CHECK(F0724_TIMELINE_Tick_Compat(&f.world.timeline,103-f.world.timeline.nowTick));f.world.gameTick=103;
 active_row=-1;for(int a=0;a<f.world.creatureAICount;a++)if(f.world.creatureAI[a].reserved0==0)active_row=a;
 CHECK(active_row>=0&&f.world.pc34ActiveGroupSourceSlotValid[active_row]==1);
 if(native){int physical;
  CHECK(F0735_TIMELINE_NativePeek_Compat(&f.world.timeline,&physical,&admittedSource,&admittedPayload)&&admittedSource.type==30);
  if(pop)CHECK(F0736_TIMELINE_NativePop_Compat(&f.world.timeline,&physical,&admittedSource,&admittedPayload));
  CHECK(thudRawGroup[5]==f.world.pc34ActiveGroupSourceSlot[active_row]&&thudRawGroup[5]!=thudGroup.cells);
 }else{
  CHECK(F0722_TIMELINE_Peek_Compat(&f.world.timeline,&admittedPayload)&&admittedPayload.aux2==30);
  if(pop)CHECK(F0723_TIMELINE_Pop_Compat(&f.world.timeline,&admittedPayload));
 }
 CHECK(admittedPayload.kind==TIMELINE_EVENT_CREATURE_REACTION&&admittedPayload.aux0==0&&admittedPayload.aux1==15&&admittedPayload.aux2==30&&admittedPayload.aux3==0);
 return 0;
}
/* Existing-public-API-only control. BASELINE_ONLY compiles out every new
 * API reference; the SAME object can link against public2445 and candidate.
 * Missing new symbols are never classified as behavioral baseline RED. */
static int source_event_equal(const struct DM1_Event_V1* a,const struct DM1_Event_V1* b)
{
 return a->map_time==b->map_time&&a->type==b->type&&a->priority==b->priority&&
  a->b_mapX==b->b_mapX&&a->b_mapY==b->b_mapY&&a->c_cell==b->c_cell&&a->c_effect==b->c_effect;
}
static int actual_invalid_dispatch(void)
{
 struct TickResult_Compat result={0};DM1RuntimeContext_Compat context=thud_context();
 struct RngState_Compat rng;
 struct DungeonGroup_Compat group;unsigned char raw[16],raw15[16];
 struct DungeonExplosion_Compat c15[4];struct ProjectileList_Compat live;
 struct DungeonProjectile_Compat c14[3];unsigned char raw14[sizeof(f.rawC14)];
 struct DM1_Event_V1 sources[DM1_EVENT_MAX_COUNT];
 struct TimelineEvent_Compat payloads[DM1_EVENT_MAX_COUNT];unsigned char present[DM1_EVENT_MAX_COUNT]={0};
 int current=-1,count;
 CHECK(!prepare_case(1,0));
 CHECK(F0735_TIMELINE_NativePeek_Compat(&f.world.timeline,&current,&admittedSource,&admittedPayload)&&admittedSource.type==30);
 f.world.pc34ActiveGroupSourceSlotValid[active_row]=0; /* Invalid binding, never repaired. */
 rng=f.world.masterRng;group=thudGroup;memcpy(raw,thudRawGroup,16);memcpy(raw15,thudRaw15,16);memcpy(c15,thudC15,sizeof(c15));live=f.world.projectiles;memcpy(c14,f.c14,sizeof(c14));memcpy(raw14,f.rawC14,sizeof(raw14));count=f.world.timeline.count;
 for(int n=0;n<f.world.timeline.capacity;n++)present[n]=(unsigned char)F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,n,&sources[n],&payloads[n]);
 int dispatched=F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context);
 if(dispatched>=0||!f.world.pc34NativeTimelineFault)fprintf(stderr,"C30 dispatch accepted invalid binding: result%d fault%d RNG%u->%u count%d->%d\n",dispatched,f.world.pc34NativeTimelineFault,rng.seed,f.world.masterRng.seed,count,f.world.timeline.count);
 CHECK(dispatched<0&&f.world.pc34NativeTimelineFault&&!memcmp(&rng,&f.world.masterRng,sizeof(rng))&&result.emissionCount==0);
 CHECK(!memcmp(&group,&thudGroup,sizeof(group))&&!memcmp(raw,thudRawGroup,16)&&!memcmp(raw15,thudRaw15,16)&&!memcmp(c15,thudC15,sizeof(c15))&&!memcmp(&live,&f.world.projectiles,sizeof(live))&&!memcmp(c14,f.c14,sizeof(c14))&&!memcmp(raw14,f.rawC14,sizeof(raw14)));
 CHECK(f.world.timeline.count==count-1);
 for(int n=0;n<f.world.timeline.capacity;n++){
  struct DM1_Event_V1 source;struct TimelineEvent_Compat payload;
  int occupied=F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,n,&source,&payload);
  if(n==current)CHECK(!occupied);
  else CHECK(occupied==present[n]&&(!occupied||(source_event_equal(&source,&sources[n])&&!memcmp(&payload,&payloads[n],sizeof(payload)))));
 }
 return 0;
}
#ifndef DM1_NATIVE_C30_ADMISSION_BASELINE_ONLY
static int prepare(int native){return prepare_case(native,1);}
static uint32_t independent_fnv(const void* data,size_t n)
{
 const unsigned char* p=data;uint32_t h=2166136261u;
 for(size_t i=0;i<n;i++)h=(h^p[i])*16777619u;
 return h;
}
static int native_read_only(enum DM1NativeGroupLosAdmissionPc34 expected)
{
 static struct GameWorld_Compat before;
 struct DungeonThings_Compat things=f.things;struct DungeonDatState_Compat dungeon=f.dungeon;
 struct DungeonMapDesc_Compat map=f.map;struct DungeonMapTiles_Compat tiles=f.tiles;
 struct DungeonGroup_Compat group=thudGroup;unsigned char raw[16],raw14[sizeof(f.rawC14)],raw15[16],rawJunk[48],squares[4];
 struct DungeonProjectile_Compat c14[3];struct DungeonExplosion_Compat c15[4];struct DungeonJunk_Compat junk[12];
 unsigned short heads[4],columns[2];DM1_GroupLosDirectionAdmissionReceiptPc34 receipt;
 before=f.world;memcpy(raw,thudRawGroup,16);memcpy(raw14,f.rawC14,sizeof(raw14));memcpy(c14,f.c14,sizeof(c14));
 memcpy(raw15,thudRaw15,16);memcpy(c15,thudC15,sizeof(c15));memcpy(rawJunk,thudRawJunk,48);memcpy(junk,thudJunk,sizeof(junk));
 memcpy(squares,f.squares,4);memcpy(heads,f.sft,sizeof(heads));memcpy(columns,f.columns,sizeof(columns));
 CHECK(dm1_v1_group_los_direction_admit_native_f0227_f0228_pc34(&f.world,&admittedSource,&admittedPayload,&receipt)==expected);
 CHECK(!memcmp(&before,&f.world,sizeof(before))&&!memcmp(&things,&f.things,sizeof(things))&&!memcmp(&dungeon,&f.dungeon,sizeof(dungeon))&&
  !memcmp(&map,&f.map,sizeof(map))&&!memcmp(&tiles,&f.tiles,sizeof(tiles))&&!memcmp(&group,&thudGroup,sizeof(group))&&!memcmp(raw,thudRawGroup,16)&&
  !memcmp(raw14,f.rawC14,sizeof(raw14))&&!memcmp(c14,f.c14,sizeof(c14))&&!memcmp(raw15,thudRaw15,16)&&!memcmp(c15,thudC15,sizeof(c15))&&
  !memcmp(rawJunk,thudRawJunk,48)&&!memcmp(junk,thudJunk,sizeof(junk))&&!memcmp(squares,f.squares,4)&&!memcmp(heads,f.sft,sizeof(heads))&&!memcmp(columns,f.columns,sizeof(columns)));
 if(expected==DM1_NATIVE_GROUP_LOS_VALID){
  struct RngState_Compat predicted=f.world.masterRng;
  predicted.seed=predicted.seed*UINT32_C(0xBB40E62D)+11u;
  unsigned rawSample=(predicted.seed>>8)&65535u;
  CHECK(receipt.valid&&receipt.primaryDirection==2&&receipt.secondaryDirection==(int)((rawSample&2u)+1u)&&
   receipt.rngBeforeFNV1a==independent_fnv(&f.world.masterRng,sizeof(f.world.masterRng))&&
   receipt.rngAfterFNV1a==independent_fnv(&predicted,sizeof(predicted))&&receipt.rawC04FNV1a==independent_fnv(thudRawGroup,16)&&
   receipt.c29C41FNV1a==independent_fnv(&admittedPayload,sizeof(admittedPayload)));
 }else CHECK(!receipt.valid);
 return 0;
}
static int positive_native(void)
{
 DM1_GroupLosDirectionAdmissionInputPc34 old;DM1_GroupLosDirectionAdmissionReceiptPc34 receipt;
 CHECK(!prepare(1));CHECK(!native_read_only(DM1_NATIVE_GROUP_LOS_VALID));
 /* Reproduce the exact old packed-cell gate failure on the genuine source
  * alias. This is a helper contrast, not a missing-symbol baseline RED. */
 memset(&old,0,sizeof(old));old.things=&f.things;old.groupIndex=0;old.activeGroup=&f.world.creatureAI[active_row];
 old.activeDirections=f.world.pc34ActiveGroupDirections[active_row];old.event=&admittedPayload;
 old.partyMapIndex=0;old.partyMapX=0;old.partyMapY=1;old.rng=&f.world.masterRng;
 CHECK(dm1_v1_group_los_direction_admit_f0227_f0228_pc34(&old,&receipt)&&!receipt.valid);
 return 0;
}
static int negative_native(int which)
{
 CHECK(!prepare(1));
 switch(which){
 case 0:thudRawGroup[5]=thudGroup.cells;break;
 case 1:f.world.pc34ActiveGroupSourceSlotValid[active_row]=0;break;
 case 2:f.world.pc34ActiveGroupSourceSlot[active_row]=-1;break;
 case 3:f.world.pc34ActiveGroupSourceSlot[active_row]=DM1_PC34_ACTIVE_GROUP_CAPACITY;break;
 case 4:f.world.creatureAI[active_row].reserved0=1;break;
 case 5:f.world.creatureAI[1]=f.world.creatureAI[active_row];f.world.creatureAICount=2;f.world.pc34ActiveGroupSourceCount=2;f.world.pc34ActiveGroupSourceSlotValid[1]=1;f.world.pc34ActiveGroupSourceSlot[1]=1;break;
 case 6:f.world.creatureAI[1]=f.world.creatureAI[active_row];f.world.creatureAI[1].reserved0=1;f.world.creatureAICount=2;f.world.pc34ActiveGroupSourceCount=2;f.world.pc34ActiveGroupSourceSlotValid[1]=1;f.world.pc34ActiveGroupSourceSlot[1]=f.world.pc34ActiveGroupSourceSlot[active_row];break;
 case 7:f.world.creatureAICount=GAMEWORLD_CREATURE_AI_CAPACITY+1;break;
 case 8:f.world.pc34ActiveGroupSourceCount=GAMEWORLD_CREATURE_AI_CAPACITY+1;break;
 case 9:admittedPayload.aux2=29;break;
 case 10:admittedSource.priority++;break;
 case 11:admittedPayload.aux3=1;break;
 case 12:admittedPayload.aux0=1;break;
 case 13:admittedPayload.aux1=14;break;
 case 14:thudRawGroup[6]^=1;break;
 case 15:thudRawGroup[4]=14;break;
 case 16:thudRawGroup[14]^=32;break;
 case 17:thudRawGroup[2]^=1;break;
 case 18:f.world.creatureAI[active_row].groupCells^=1;break;
 case 19:f.world.pc34ActiveGroupDirections[active_row]^=1;break;
 case 20:f.world.creatureAI[active_row].groupDirection=1;break;
 case 21:f.world.creatureAI[active_row].groupMapX=1;break;
 case 22:f.world.creatureAI[active_row].creatureType=14;break;
 case 23:f.world.pc34ActiveGroupHistory[active_row].valid=0;break;
 case 24:thudRawGroup[15]^=1;break;
 case 25:{int h=F0510_DUNGEON_GetSquareFirstThingIndex_Compat(&f.dungeon,0,0,0);CHECK(h>=0);f.sft[h]=(4<<10)|1;break;}
 case 26:tw(thudRawGroup,4<<10);thudGroup.next=4<<10;break;
 case 27:f.things.groups=NULL;break;
 case 28:admittedSource.map_time=DM1_MAP_TIME_MAKE(255,103);admittedPayload.mapIndex=255;break;
 case 29:admittedPayload.aux4&=~0x100;break;
 case 30:admittedSource.priority++;admittedPayload.aux4=(admittedPayload.aux4&~255)|admittedSource.priority;break;
 case 31:f.world.party.mapIndex=1;break;
 case 32:f.world.party.mapX=2;break;
 case 33:f.world.party.mapY=2;break;
 default:return 1;
 }
 /* GROUP.C F0209 never reads the priority back: the event may have been made
  * for another group that has since left this square (case30). */
 if(native_read_only(which==30?DM1_NATIVE_GROUP_LOS_VALID:DM1_NATIVE_GROUP_LOS_INVALID)){fprintf(stderr,"C30 negative case%d\n",which);return 1;}
 return 0;
}
/* MOVESENS.C F0267:878-885 leaves the events of a square in place when a group
 * walks on. GROUP.C F0209:1906-1916 gives them to the group that stands there
 * when they fire; they must not stop the game. */
static int inherited_event_dispatch(void)
{
 struct TickResult_Compat result={0};DM1RuntimeContext_Compat context=thud_context();
 int physical=-1;
 CHECK(!prepare_case(1,0));
 CHECK(F0735_TIMELINE_NativePeek_Compat(&f.world.timeline,&physical,&admittedSource,&admittedPayload)&&admittedSource.type==30);
 f.world.timeline.events[physical].aux0=1;f.world.timeline.events[physical].aux1=14;
 CHECK(F0729a_TIMELINE_ValidateNativePC34_Compat(&f.world.timeline));
 CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context)>=1);
 CHECK(!f.world.pc34NativeTimelineFault);
 return 0;
}
static int actual_empty_source_ignore(void)
{
 CHECK(!prepare(1));
 /* C30 is unowned by a frozen group ID in original EVENT. A valid current
  * empty floor is a legitimate F0175 miss; no forged event is enqueued. */
 admittedSource.b_mapX=1;admittedSource.b_mapY=1;admittedPayload.mapX=1;admittedPayload.mapY=1;
 CHECK(!native_read_only(DM1_NATIVE_GROUP_LOS_LEGIT_SOURCE_IGNORE));return 0;
}
static int compact_legacy(void)
{
 DM1_GroupLosDirectionAdmissionInputPc34 in;DM1_GroupLosDirectionAdmissionReceiptPc34 receipt;
 CHECK(!prepare(0));CHECK(thudRawGroup[5]==thudGroup.cells);
 memset(&in,0,sizeof(in));in.things=&f.things;in.groupIndex=0;in.activeGroup=&f.world.creatureAI[active_row];
 in.activeDirections=f.world.pc34ActiveGroupDirections[active_row];in.event=&admittedPayload;
 in.partyMapIndex=0;in.partyMapX=0;in.partyMapY=1;in.rng=&f.world.masterRng;
 struct RngState_Compat before=f.world.masterRng;
 CHECK(dm1_v1_group_los_direction_admit_f0227_f0228_pc34(&in,&receipt)&&receipt.valid&&!memcmp(&before,&f.world.masterRng,sizeof(before)));
 thudRawGroup[5]^=1;
 CHECK(dm1_v1_group_los_direction_admit_f0227_f0228_pc34(&in,&receipt)&&!receipt.valid&&!memcmp(&before,&f.world.masterRng,sizeof(before)));
 return 0;
}
static int prefix65_chain(void)
{
 unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,0,0,0);
 CHECK(f.things.sensorCount==65&&f.things.thingCounts[3]==65&&f.dungeon.header.thingCounts[3]==65);
 for(int n=0;n<65;n++){
  const struct DungeonSensor_Compat* sensor=&prefixSensors[n];
  unsigned short next=(unsigned short)(n<64?((3<<10)|(n+1)):(4<<10));
  CHECK(thing==(unsigned short)((3<<10)|n)&&sensor->next==next&&read_u16(prefixRaw[n])==next&&
   read_u16(prefixRaw[n]+2)==0&&read_u16(prefixRaw[n]+4)==0&&read_u16(prefixRaw[n]+6)==0&&
   sensor->sensorType==0&&sensor->sensorData==0&&!sensor->onceOnly&&!sensor->effect&&!sensor->revertEffect&&
   !sensor->audible&&!sensor->value&&!sensor->localEffect&&!sensor->ornamentOrdinal&&!sensor->targetCell&&
   !sensor->targetMapX&&!sensor->targetMapY&&!sensor->localMultiple);
  thing=sensor->next;
 }
 CHECK(thing==(4<<10));return 0;
}
static int prefix65_paid_owners(void)
{
 int clouds=0;
 CHECK(thudGroup.count==1&&thudGroup.cells==14&&thudGroup.health[0]>0&&thudGroup.health[1]>0&&
  thudGroup.slot==THING_ENDOFLIST&&thudGroup.next!=THING_NONE);
 CHECK(!f.world.projectiles.count&&!f.world.projectiles.entries[0].reserved3&&f.world.projectiles.entries[0].slotIndex==-1&&
  f.c14[0].next==THING_NONE&&read_u16(f.rawC14[0])==THING_NONE&&f.c14[0].slot==0xff80&&
  read_u16(f.rawC14[0]+2)==f.c14[0].slot&&f.rawC14[0][4]==f.c14[0].kineticEnergy&&f.rawC14[0][5]==f.c14[0].attack&&
  read_u16(f.rawC14[0]+6)==f.c14[0].eventIndex&&f.c14[0].eventIndex<f.world.timeline.capacity);
 for(int n=0;n<f.world.timeline.capacity;n++){
  struct DM1_Event_V1 source;struct TimelineEvent_Compat payload;unsigned short thing;unsigned char priority;
  if(!F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,n,&source,&payload)||source.type!=25)continue;
  CHECK(dm1_v1_c25_owner_receipt_unpack_pc34(payload.aux4,&thing,&priority)&&THING_GET_TYPE(thing)==15&&THING_GET_INDEX(thing)<4);
  unsigned index=THING_GET_INDEX(thing);int live=payload.aux0;
  CHECK(live>=0&&live<EXPLOSION_LIST_CAPACITY&&source.map_time==DM1_MAP_TIME_MAKE(0,103)&&source.priority==priority&&
   (source.c_cell|((unsigned)source.c_effect<<8))==thing&&payload.kind==TIMELINE_EVENT_EXPLOSION_ADVANCE&&
   payload.fireAtTick==103&&thudC15[index].next!=THING_NONE&&thudC15[index].type==0&&
   read_u16(thudRaw15+4*index)==thudC15[index].next&&(thudRaw15[4*index+2]&127u)==0&&thudRaw15[4*index+3]==thudC15[index].attack&&
   f.world.explosions.entries[live].explosionType==0&&f.world.explosions.entries[live].creatorProjectileSlot==0&&
   f.world.explosions.entries[live].sourceC15Fingerprint==(uint32_t)payload.aux3);
  clouds++;
 }
 CHECK(clouds==1&&f.world.explosions.count==1);return 0;
}
static int prefix65_native_helper(void)
{
 prefix65_enabled=1;int prepared=prepare_case(1,1);prefix65_enabled=0;
 CHECK(!prepared);CHECK(!prefix65_chain());CHECK(!prefix65_paid_owners());
 CHECK(thudRawGroup[5]==f.world.pc34ActiveGroupSourceSlot[active_row]&&thudRawGroup[5]!=14);
 CHECK(!native_read_only(DM1_NATIVE_GROUP_LOS_VALID));CHECK(!prefix65_chain());CHECK(!prefix65_paid_owners());
 return 0;
}
static int prefix65_original_c37_handler(void)
{
 struct TickResult_Compat result;struct DM1_Event_V1 source;struct TimelineEvent_Compat payload;int physical;
 prefix65_enabled=prefix65_original_c37=1;
 int constructed=drop_fixture(&f.world,1,1,0,32,0);
 prefix65_enabled=prefix65_original_c37=0;
 CHECK(constructed);CHECK(!prefix65_chain());
 CHECK(F0735_TIMELINE_NativePeek_Compat(&f.world.timeline,&physical,&source,&payload)&&source.type==37&&
  source.map_time==DM1_MAP_TIME_MAKE(0,101)&&source.b_mapX==0&&source.b_mapY==0&&payload.kind==TIMELINE_EVENT_CREATURE_REACTION&&
  payload.aux0==0&&payload.aux1==15&&payload.aux2==37&&f.world.timeline.count==1);
 uint64_t beforeSequence=f.world.pc34C71Visibility.sequence;
 uint32_t expected=f.world.masterRng.seed*UINT32_C(0xBB40E62D)+11u;
 unsigned short hp[4];memcpy(hp,thudGroup.health,sizeof(hp));
 CHECK(phase(&f.world,101,&result)>=1&&!f.world.pc34NativeTimelineFault);
 /* GROUP.C F0209:2000 then2101: C37 WANDER actually calls F0200 after
  * one F0228 draw. This does NOT lock C30's incorrect eager visibility. */
 const DM1_PC34_C71VisibilityReceipt* seen=&f.world.pc34C71Visibility;
 CHECK(seen->sequence==beforeSequence+1&&seen->sourceTick==101&&seen->eventType==37&&seen->groupIndex==0&&
  seen->fromX==0&&seen->fromY==0&&seen->toX==0&&seen->toY==1&&seen->rngBefore==expected);
 CHECK(!prefix65_chain()&&thudGroup.count==1&&!memcmp(hp,thudGroup.health,sizeof(hp))&&
  !f.world.projectiles.count&&!f.world.explosions.count&&thudGroup.next==THING_ENDOFLIST);
 return 0;
}
static int read_only_input_variants(void)
{
 CHECK(!prepare(1));
 /* Explicit read-only API input variant, not a game transition or post-hit
  * repair used to admit an actual engine command: stored Direction differs
  * coherently from ACTIVE packed directions. */
 thudGroup.direction=1;thudRawGroup[15]=(unsigned char)((thudRawGroup[15]&~3u)|1u);
 CHECK(f.world.pc34ActiveGroupDirections[active_row]==0&&f.world.creatureAI[active_row].groupDirection==0);
 CHECK(!native_read_only(DM1_NATIVE_GROUP_LOS_VALID));
 CHECK(!prepare(1));
 /* Valid mapped party1 is a separate const-API input variant. Original
  * offparty exit reads no ACTIVE or SFT; no copied input is enqueued. */
 thudMaps[0]=thudMaps[1]=f.map;thudTiles[0]=thudTiles[1]=f.tiles;
 f.dungeon.maps=thudMaps;f.dungeon.tiles=thudTiles;f.dungeon.header.mapCount=2;
 f.world.partyMapIndex=f.world.party.mapIndex=1;
 f.world.creatureAICount=f.world.pc34ActiveGroupSourceCount=0;
 f.things.groups=NULL;f.things.squareFirstThings=NULL;
 CHECK(!native_read_only(DM1_NATIVE_GROUP_LOS_LEGIT_SOURCE_IGNORE));
 return 0;
}
#endif
int main(void)
{
 CHECK(!actual_invalid_dispatch());
#ifndef DM1_NATIVE_C30_ADMISSION_BASELINE_ONLY
 CHECK(!positive_native());
 for(int n=0;n<34;n++)CHECK(!negative_native(n));
 CHECK(!inherited_event_dispatch());
 CHECK(!actual_empty_source_ignore());CHECK(!compact_legacy());CHECK(!read_only_input_variants());
 CHECK(!prefix65_native_helper());CHECK(!prefix65_original_c37_handler());
#endif
 #ifdef DM1_NATIVE_C30_ADMISSION_BASELINE_ONLY
 puts("PASS existing F0887 invalid native C30 binding fail-stop; no new API dependency");
#else
 puts("PASS native C30 raw ACTIVE alias admission/invalid bindings/compact legacy; component-only");
#endif
 return 0;
}
