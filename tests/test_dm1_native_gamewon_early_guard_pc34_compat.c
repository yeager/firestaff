/* Observation-free public2445 regression. Constructed decoded inputs, not
 * original-media/native-boot proof. GROUP F0186/F0188 -> SOUND F0064 mode2.
 * No receipt injection, post-hit repair, renderer cache or PCM callback. */
#define main gamewon_existing_birth_main
#include "test_dm1_native_projectile_birth_pc34_compat.c"
#undef main
#include "m11_game_view.h"
#include "dm1_v1_f0267_group_physical_pc34_compat.h"
#include "firestaff/dm1/v1/G0494_pc34_compat.h"
#include "dm1_v1_projectile_impact_attack_f0216_pc34_compat.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include "dm1_v1_action_xp_graphic560_pc34_compat.h"
#include "dm1_v1_c25_owner_receipt_pc34_compat.h"
#include <stdlib.h>
static int thud_wall_heap;
static int winningFixtureCreature=23;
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
 thudGroup.creatureType=(unsigned char)winningFixtureCreature;thudGroup.count=(unsigned char)(partial?1:0);thudGroup.cells=(unsigned char)(partial?14:255);
 /* Declared high-health source component: both immune Chaos and ordinary
  * control survive the actual paid impact, leaving a genuine queued C30. */
 thudGroup.health[0]=4096;
 if(thud_wall_heap)thudGroup.cells=0;
 thudGroup.health[1]=(unsigned short)(partial?500:0);
 tw(thudRawGroup,thudGroup.next);tw(thudRawGroup+2,thudGroup.slot);thudRawGroup[4]=(unsigned char)winningFixtureCreature;thudRawGroup[5]=thudGroup.cells;
 for(int n=0;n<4;n++)tw(thudRawGroup+6+2*n,thudGroup.health[n]);
 tw(thudRawGroup+14,partial?32:0);
 f.things.groups=&thudGroup;f.things.groupCount=f.things.thingCounts[4]=f.dungeon.header.thingCounts[4]=1;f.things.rawThingData[4]=thudRawGroup;
 f.map.creatureTypeCount=1;f.map.allowedCreatureTypes[0]=(unsigned char)winningFixtureCreature;f.map.difficulty=1;
 f.squares[2]=(unsigned char)(DUNGEON_ELEMENT_WALL<<5);
 if(offparty||thud_wall_heap){
  thudMaps[0]=thudMaps[1]=f.map;thudTiles[0]=thudTiles[1]=f.tiles;
  memcpy(thudSecondSquares,f.squares,4);thudTiles[1].squareData=thudSecondSquares;
  for(int n=0;n<8;n++)thudHeads[n]=THING_NONE;
  memset(thudColumns,0,sizeof(thudColumns));f.dungeon.maps=thudMaps;f.dungeon.tiles=thudTiles;
  f.dungeon.header.mapCount=2;f.dungeon.dungeonColumnCount=4;f.dungeon.columnsCumulativeSquareFirstThingCount=thudColumns;
  /* Canonical PRE-INPUT source SFT: existing heads only on the group
   * square and, for the full heap, the other projectile's separate tile. */
  f.things.squareFirstThings=thudHeads;
  if(thud_wall_heap){
   f.squares[0]|=0x10;thudSecondSquares[3]|=0x10;
   thudHeads[0]=thudHeads[1]=THING_ENDOFLIST;
   thudColumns[0]=0;thudColumns[1]=thudColumns[2]=thudColumns[3]=1;
   f.dungeon.header.squareFirstThingCount=f.things.squareFirstThingCount=2;
  }else{
   thudSecondSquares[0]|=0x10;thudSecondSquares[1]|=0x10;
   thudHeads[0]=thudHeads[1]=THING_ENDOFLIST;
   thudColumns[0]=thudColumns[1]=thudColumns[2]=0;thudColumns[3]=2;
   f.dungeon.header.squareFirstThingCount=f.things.squareFirstThingCount=2;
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
  if(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(w,&boot)!=1||!postpone_c37(w,native))return 0;
  if(native){
   /* PRE-INPUT constructor boundary for the separately open F0183 rawalias
    * projection gap; no claim that this test fixes native first boot. */
   int a=-1;for(int n=0;n<w->creatureAICount;n++)if(w->creatureAI[n].reserved0==0)a=n;
   if(a<0||!w->pc34ActiveGroupSourceSlotValid[a])return 0;
   if(thud_wall_heap){if(thudRawGroup[5]!=w->pc34ActiveGroupSourceSlot[a])return 0;}
   else thudRawGroup[5]=(unsigned char)w->pc34ActiveGroupSourceSlot[a];
  }
 }
 return 1;
}
static void adopt(M11_GameViewState* v)
{
 M11_GameView_Init(v);v->active=1;v->world=f.world;v->world.ownsDungeon=0;
 v->sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;strcpy(v->sourceId,"dm1");strcpy(v->bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e");
}

/* Winning-world cases below are explicitly const-input variants of a real
 * pre-win projectile/C30 history. They do not replay or manufacture FUSE. */
#include "dm1_v1_group_los_direction_admission_pc34_compat.h"
static struct DM1_Event_V1 actualSource;
static struct TimelineEvent_Compat actualPayload;
static int prepare_existing_event(int creature,int leaveQueued)
{
 static M11_GameViewState view;struct TickResult_Compat result;int physical,ok=0;
 winningFixtureCreature=creature;
 CHECK(drop_fixture(&f.world,1,0,0,32,0));adopt(&view);
#define BIRTH(c) do{if(!(c)){fprintf(stderr,"GameWon source constructor failed creature%d line%d T%u fault%d\n",creature,__LINE__,view.world.gameTick,view.world.pc34NativeTimelineFault);goto done;}}while(0)
 BIRTH(M11_GameView_OpenSpellPanel(&view)&&M11_GameView_EnterRune(&view,5)&&
  M11_GameView_EnterRune(&view,3)&&M11_GameView_EnterRune(&view,3));
 BIRTH(M11_GameView_CastSpell(&view)&&view.world.gameTick==101&&!view.world.gameWon&&
  !view.world.pc34NativeTimelineFault);
 BIRTH(phase(&view.world,101,&result)>=1&&phase(&view.world,102,&result)>=1&&
  !view.world.pc34NativeTimelineFault&&!view.world.gameWon);
 BIRTH(thudGroup.next!=THING_NONE&&thudGroup.creatureType==creature&&thudGroup.health[0]>0);
 BIRTH(F0724_TIMELINE_Tick_Compat(&view.world.timeline,103-view.world.timeline.nowTick));
 view.world.gameTick=103;
 BIRTH(F0735_TIMELINE_NativePeek_Compat(&view.world.timeline,&physical,&actualSource,&actualPayload)&&actualSource.type==30);
 if(!leaveQueued) BIRTH(F0736_TIMELINE_NativePop_Compat(&view.world.timeline,&physical,&actualSource,&actualPayload));
 BIRTH(actualPayload.kind==TIMELINE_EVENT_CREATURE_REACTION&&actualPayload.aux0==0&&
  actualPayload.aux1==creature&&actualPayload.aux2==30);
 f.world=view.world;ok=1;
done:M11_GameView_Shutdown(&view);
#undef BIRTH
 CHECK(ok);return 0;
}
static int probe(const struct GameWorld_Compat* world,const struct DM1_Event_V1* source,
 const struct TimelineEvent_Compat* payload,enum DM1NativeGroupLosAdmissionPc34 expected)
{
 static struct GameWorld_Compat before;
 struct DungeonThings_Compat things=*world->things;
 struct DungeonGroup_Compat group=world->things->groups[0];
 unsigned char raw[16];struct DM1_Event_V1 sourceBefore=*source;
 struct TimelineEvent_Compat payloadBefore=*payload;
 DM1_GroupLosDirectionAdmissionReceiptPc34 receipt;
 before=*world;memcpy(raw,world->things->rawThingData[4],16);
 CHECK(dm1_v1_group_los_direction_admit_native_f0227_f0228_pc34(world,source,payload,&receipt)==expected);
 CHECK(!memcmp(&before,world,sizeof(before))&&!memcmp(&things,world->things,sizeof(things))&&
  !memcmp(&group,world->things->groups,sizeof(group))&&!memcmp(raw,world->things->rawThingData[4],16)&&
  !memcmp(&sourceBefore,source,sizeof(sourceBefore))&&!memcmp(&payloadBefore,payload,sizeof(payloadBefore)));
 CHECK(expected==DM1_NATIVE_GROUP_LOS_VALID?receipt.valid:!receipt.valid);
 return 0;
}
static void absent_active_variant(struct GameWorld_Compat* world)
{
 /* Declared winning-world input for the dispatch control and const
  * variants below; this does not claim a naturally replayed FUSE victory. */
 world->creatureAICount=world->pc34ActiveGroupSourceCount=0;
 memset(world->creatureAI,0,sizeof(world->creatureAI));
 memset(world->pc34ActiveGroupSourceSlotValid,0,sizeof(world->pc34ActiveGroupSourceSlotValid));
 memset(world->pc34ActiveGroupHistory,0,sizeof(world->pc34ActiveGroupHistory));
}
/* Existing-dispatch behavioral control first. The winning starting World is
 * declared here, not claimed as a naturally replayed FUSE victory. No timer
 * is reinserted: the actual impact-produced C30 remains in its source slot. */
static int winning_existing_dispatch_control(void)
{
 struct DM1_Event_V1 future[2],source;struct TimelineEvent_Compat payload;
 int slots[2],futureCount=0,c30=0,c25=0;unsigned seed;
 struct TickResult_Compat result;
 CHECK(!prepare_existing_event(23,1));
 CHECK(f.world.gameTick==103&&!f.world.gameWon&&!f.world.pc34NativeTimelineFault);
 for(int n=0;n<f.world.timeline.capacity;n++) {
  if(!F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,n,&source,&payload))continue;
  if(source.type==30){CHECK(payload.fireAtTick==103);c30++;}
  else if(source.type==25){
   CHECK(payload.fireAtTick==103&&DM1_MAP_TIME_MAP(source.map_time)==0&&
    !source.b_mapX&&!source.b_mapY&&!payload.mapIndex&&!payload.mapX&&!payload.mapY&&
    (f.squares[0]>>5)==DUNGEON_ELEMENT_CORRIDOR);c25++;
  }else{
   CHECK(futureCount<2&&(source.type==37||source.type==11)&&payload.fireAtTick>103);
   slots[futureCount]=n;future[futureCount++]=source;
  }
 }
 CHECK(c30==1&&c25==1&&futureCount==2&&f.world.timeline.count==4);
 /* The only remaining explosion is the corridor Fireball, whose F0220
  * retirement performs exactly one source LCG draw and creates no child. */
 CHECK(thudC15[0].next!=THING_NONE&&thudC15[0].type==0);
 for(int n=1;n<4;n++)CHECK(thudC15[n].next==THING_NONE);
 f.world.gameWon=1;absent_active_variant(&f.world);
 seed=f.world.masterRng.seed;
 DM1_PC34_C71VisibilityReceipt visibility=f.world.pc34C71Visibility;
 CHECK(phase(&f.world,103,&result)==2&&!f.world.pc34NativeTimelineFault);
 CHECK(f.world.masterRng.seed==(unsigned)(seed*UINT32_C(3141592621)+11u));
 CHECK(!memcmp(&visibility,&f.world.pc34C71Visibility,sizeof(visibility)));
 CHECK(f.world.timeline.count==2&&thudC15[0].next==THING_NONE);
 for(int n=0;n<2;n++) {
  CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,slots[n],&source,&payload));
  CHECK(!memcmp(&source,&future[n],sizeof(source)));
 }
 return 0;
}
static int winning_chaos_controls(void)
{
 static struct GameWorld_Compat variant;
 struct DM1CreatureInfo_Compat info;struct DM1_Event_V1 source;
 struct TimelineEvent_Compat payload;struct DungeonThings_Compat things;
 struct DungeonGroup_Compat group;unsigned char raw[16];
 CHECK(!prepare_existing_event(23,0));
 CHECK(F0890d_ORCH_GetCreatureInfoForWorld_Compat(&f.world,23,&info)&&(info.attributes&DM1_ATTR_ARCHENEMY));
 CHECK(!probe(&f.world,&actualSource,&actualPayload,DM1_NATIVE_GROUP_LOS_VALID));
 variant=f.world;variant.gameWon=1;
 CHECK(!probe(&variant,&actualSource,&actualPayload,DM1_NATIVE_GROUP_LOS_LEGIT_SOURCE_IGNORE));
 absent_active_variant(&variant);
 CHECK(!probe(&variant,&actualSource,&actualPayload,DM1_NATIVE_GROUP_LOS_LEGIT_SOURCE_IGNORE));
 variant.gameWon=0;
 CHECK(!probe(&variant,&actualSource,&actualPayload,DM1_NATIVE_GROUP_LOS_INVALID));
 variant.gameWon=1;source=actualSource;payload=actualPayload;payload.fireAtTick++;
 CHECK(!probe(&variant,&source,&payload,DM1_NATIVE_GROUP_LOS_INVALID));
 /* Another group may have stepped in since the event got its priority. */
 payload=actualPayload;source.priority++;payload.aux4=(payload.aux4&~255)|source.priority;
 CHECK(!probe(&variant,&source,&payload,DM1_NATIVE_GROUP_LOS_LEGIT_SOURCE_IGNORE));
 source=actualSource;payload=actualPayload;payload.aux1=22;
 CHECK(!probe(&variant,&source,&payload,DM1_NATIVE_GROUP_LOS_INVALID));
 /* Const typed/raw source identity variants; no runtime record is changed. */
 things=f.things;group=thudGroup;memcpy(raw,thudRawGroup,16);
 things.groups=&group;things.rawThingData[4]=raw;variant.things=&things;
 raw[4]^=1;
 CHECK(!probe(&variant,&actualSource,&actualPayload,DM1_NATIVE_GROUP_LOS_INVALID));
 group.creatureType=raw[4]=255;payload=actualPayload;payload.aux1=255;
 CHECK(!probe(&variant,&actualSource,&payload,DM1_NATIVE_GROUP_LOS_INVALID));
 return 0;
}
static int ordinary_creature_has_no_win_ignore(void)
{
 static struct GameWorld_Compat variant;struct DM1CreatureInfo_Compat info;
 CHECK(!prepare_existing_event(15,0));
 CHECK(F0890d_ORCH_GetCreatureInfoForWorld_Compat(&f.world,15,&info)&&!(info.attributes&DM1_ATTR_ARCHENEMY));
 variant=f.world;variant.gameWon=1;
 CHECK(!probe(&variant,&actualSource,&actualPayload,DM1_NATIVE_GROUP_LOS_VALID));
 absent_active_variant(&variant);
 CHECK(!probe(&variant,&actualSource,&actualPayload,DM1_NATIVE_GROUP_LOS_INVALID));
 return 0;
}
int main(void)
{
 CHECK(!winning_existing_dispatch_control());
 CHECK(!winning_chaos_controls());CHECK(!ordinary_creature_has_no_win_ignore());
 puts("PASS source archenemy GameWon early ignore; declared winning-world component, not replayed FUSE");
 return 0;
}
