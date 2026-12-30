/* Native C72: actual paid Ya Bro -> original C08 flask -> public pointer
 * pickup/inventory/mouth -> physical C72 -> actual source expiry. Constructed
 * source fixture, no ordinary native boot or original pixel claim. */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_pc34_c72_native_timeline.h"
#include "dm1_pc34_c11_native_timeline.h"
#include "dm1_v1_sound_pc34_compat.h"
#include "m11_game_view.h"
#include "dm1_v1_resident_tp_fixture.h"
static struct GameWorld_Compat world;
static struct TickResult_Compat result;
static int setup(int capacity)
{
 memset(&world,0,sizeof(world));RT_CHECK(F0881_WORLD_InitDefault_Compat(&world,123));
 world.gameTick=100;world.party.mapIndex=world.partyMapIndex=0;
 RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&world.timeline,100,capacity));
 memset(&result,0,sizeof(result));return 1;
}
static void heroes(struct GameWorld_Compat* w,int count)
{
 w->party.championCount=count;w->party.activeChampionIndex=0;
 for(int hero=0;hero<count;hero++) {
  struct ChampionState_Compat* h=&w->party.champions[hero];h->present=1;
  h->hp.current=h->hp.maximum=100;h->mana.current=h->mana.maximum=200;
  h->stamina.current=h->stamina.maximum=500;h->food=h->water=1500;h->cell=(uint8_t)hero;
  for(int k=0;k<CHAMPION_SLOT_COUNT;k++)h->inventory[k]=THING_NONE;
  for(int k=0;k<CHAMPION_ATTR_COUNT;k++)h->attributes[k]=100;
  for(int k=0;k<20;k++)w->lifecycle.champions[hero].skills20[k].experience=10000000;
 }
}

static int at(unsigned tick)
{
 RT_CHECK(tick>=world.timeline.nowTick&&F0724_TIMELINE_Tick_Compat(&world.timeline,tick-world.timeline.nowTick));
 world.gameTick=tick;memset(&result,0,sizeof(result));return 1;
}
static int core_sparse_signed(int old,int signedDelta,int dead)
{
 struct DM1_Event_V1 source;struct TimelineEvent_Compat payload;
 static struct GameWorld_Compat copy;struct RngState_Compat rng;uint32_t hash,hash2;int expected;
 RT_CHECK(setup(16));heroes(&world,2);world.lifecycle.champions[1].shieldDefense=(int16_t)old;
 if(dead)world.party.champions[1].hp.current=0;
 for(int i=0;i<7;i++)RT_CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&world,0));
 /* Controlled applied-state constructor boundary; the current signed
  * EVENT edge below need not equal the accumulated shield value. The real
  * paid mouth caller is exercised separately, without resource seeding. */
 RT_CHECK(DM1_PC34_C72PublishApplied(&world,1,12));
 for(int i=0;i<7;i++)RT_CHECK(F0734_TIMELINE_NativeRemove_Compat(&world.timeline,i,NULL,NULL));
 RT_CHECK(world.timeline.count==1&&F0731_TIMELINE_NativeSlotLookup_Compat(&world.timeline,7,&source,&payload)&&
  source.type==72&&source.priority==1&&source.b_mapX==12&&!source.b_mapY&&!source.c_cell&&!source.c_effect&&
  payload.fireAtTick==244&&DM1_PC34_C72BindingMatches(&source,&payload));
 /* Current EVENT B is signed; unused C remains opaque on actual physical
  * update/pop. This is an admitted constructed-current-state edge case. */
 unsigned bits=(unsigned)signedDelta&65535u;source.b_mapX=(uint8_t)bits;source.b_mapY=(uint8_t)(bits>>8);
 source.c_cell=0x34;source.c_effect=0xab;payload.aux1=signedDelta;payload.aux3=0xab34;
 RT_CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(&world.timeline,7,&source,&payload,0)&&
  F0891_ORCH_WorldHash_Compat(&world,&hash));copy=world;
 RT_CHECK(F0891_ORCH_WorldHash_Compat(&copy,&hash2)&&hash==hash2&&
  DM1_PC34_C72Subtract(old,signedDelta,&expected));
 copy=world;copy.timeline.events[7].aux3^=1;
 static struct TimelineQueue_Compat malformed;malformed=copy.timeline;
 RT_CHECK(!F0891_ORCH_WorldHash_Compat(&copy,&hash2)&&!F0884_ORCH_SourceInputBoundaryReady_Compat(&copy)&&
  F0887_ORCH_DispatchTimelineEvents_Compat(&copy,&result)==-1&&copy.pc34NativeTimelineFault&&
  !memcmp(&malformed,&copy.timeline,sizeof(malformed))&&!memcmp(&copy.masterRng,&world.masterRng,sizeof(world.masterRng)));
 rng=world.masterRng;RT_CHECK(at(250));
 static struct TimelineQueue_Compat queue;queue=world.timeline;copy=world;
 RT_CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&copy,NULL)==-1&&copy.pc34NativeTimelineFault&&
  !memcmp(&queue,&copy.timeline,sizeof(queue))&&copy.lifecycle.champions[1].shieldDefense==old);
 copy=world;struct TickResult_Compat full={0};full.emissionCount=TICK_EMISSION_CAPACITY;
 RT_CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&copy,&full)==-1&&copy.pc34NativeTimelineFault&&
  !memcmp(&queue,&copy.timeline,sizeof(queue)));
 RT_CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&world,&result)==1&&!world.pc34NativeTimelineFault&&
  !world.timeline.count&&world.lifecycle.champions[1].shieldDefense==expected&&
  result.emissionCount==1&&result.emissions[0].kind==EMIT_DM1_PC34_C72_STATUS_REDRAW&&
  result.emissions[0].payload[0]==1&&result.emissions[0].payload[1]==expected&&
  result.emissions[0].payload[3]==250&&!memcmp(&rng,&world.masterRng,sizeof(rng)));
 return 1;
}
static int same_time_physical_status_order(void)
{
 struct DM1_Event_V1 source;struct TimelineEvent_Compat payload;int physical;
 static struct GameWorld_Compat copy;static struct TickResult_Compat partial;
 RT_CHECK(setup(8));heroes(&world,2);
 world.lifecycle.champions[0].shieldDefense=world.lifecycle.champions[1].shieldDefense=12;
 RT_CHECK(DM1_PC34_C72PublishApplied(&world,0,12)&&DM1_PC34_C72PublishApplied(&world,1,12)&&
  F0735_TIMELINE_NativePeek_Compat(&world.timeline,&physical,&source,&payload)&&source.priority==1&&physical==1);
 RT_CHECK(at(244));copy=world;memset(&partial,0,sizeof(partial));partial.emissionCount=TICK_EMISSION_CAPACITY-1;
 /* First genuine source pop succeeds; second required STATUS output faults
  * before its pop. Do not fabricate rollback of the first source mutation. */
 RT_CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&copy,&partial)==-1&&copy.pc34NativeTimelineFault&&
  copy.timeline.count==1&&copy.lifecycle.champions[1].shieldDefense==0&&
  copy.lifecycle.champions[0].shieldDefense==12&&
  F0731_TIMELINE_NativeSlotLookup_Compat(&copy.timeline,0,&source,&payload)&&source.priority==0&&
  partial.emissions[TICK_EMISSION_CAPACITY-1].kind==EMIT_DM1_PC34_C72_STATUS_REDRAW&&
  partial.emissions[TICK_EMISSION_CAPACITY-1].payload[0]==1);
 struct RngState_Compat rng=world.masterRng;
 RT_CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&world,&result)==2&&!world.pc34NativeTimelineFault&&
  !world.timeline.count&&!world.lifecycle.champions[0].shieldDefense&&!world.lifecycle.champions[1].shieldDefense&&
  result.emissionCount==2&&result.emissions[0].payload[0]==1&&!result.emissions[1].payload[0]&&
  !memcmp(&rng,&world.masterRng,sizeof(rng)));
 return 1;
}
static int inventory(M11_GameViewState* view,int hero)
{
 int x,y,w,h;RT_CHECK(M11_GameView_GetV1StatusNameZone(hero,&x,&y,&w,&h));
 int clicked=M11_GameView_HandlePointerButton(view,x+w/2,y+h/2,M11_DM1_MOUSE_MASK_RIGHT);
 (void)M11_GameView_HandlePointerButtonRelease(view,x+w/2,y+h/2,M11_DM1_MOUSE_MASK_RIGHT);
 for(int q=0;q<8;q++)(void)M11_GameView_PollDm1SourceCommands(view);
 return clicked!=M11_GAME_INPUT_IGNORED&&view->inventoryPanelActive&&view->dm1InventoryChampionOrdinal==hero+1;
}
/* Owned synthetic four-sample PCM in the same valid resident-bank shape as
 * test_m11_dm1_pc34_source_sound_owner. This proves the real swallow route,
 * not original sample identity or physical device playback. */
static void swallow_bank(M11_GameViewState* view)
{
 static unsigned char bank[5714];
 memset(bank,0,sizeof(bank));bank[0]=1;bank[1]=128;bank[2]=201;bank[3]=2;
 bank[4+2*678]=6;bank[5709]=4;
 bank[5710]=0;bank[5711]=127;bank[5712]=128;bank[5713]=255;
 view->assetLoader.ownedBuffer=bank;view->assetLoader.ownedBufferSize=sizeof(bank);
 view->audioState.initialized=1;view->audioState.lastSoundIndex=-1;
}
static int paid_mouth(int ordinal,int oldDefense,int failMode)
{
 static M11_GameViewState view;static struct DungeonThings_Compat things;
 static struct DungeonPotion_Compat potion;static unsigned char raw[4];int ok=0,x,y,w,h;
 struct DM1_Event_V1 source;struct TimelineEvent_Compat payload;
 unsigned short flask=(unsigned short)(THING_TYPE_POTION<<10);
 RT_CHECK(setup(16));heroes(&world,2);
 memset(&things,0,sizeof(things));memset(&potion,0,sizeof(potion));
 raw[0]=0xfe;raw[1]=0xff;raw[2]=3;raw[3]=20;
 potion.next=THING_ENDOFLIST;potion.power=3;potion.type=20;
 if(ordinal==6){potion.doNotDiscard=1;raw[3]|=128u;}
 things.loaded=1;things.potions=&potion;things.potionCount=things.thingCounts[8]=1;things.rawThingData[8]=raw;
 world.things=&things;world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]=flask;
 world.lifecycle.champions[1].shieldDefense=(int16_t)oldDefense;
 M11_GameView_Init(&view);view.active=1;view.world=world;view.world.ownsDungeon=0;
 view.sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;strcpy(view.sourceId,"dm1");
 strcpy(view.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e");
 swallow_bank(&view);
#define UI_REQUIRE(c) do{if(!(c)){fprintf(stderr,"C72 UI fail line%d ordinal%d old%d mode%d T%u fault%d\n",__LINE__,ordinal,oldDefense,failMode,view.world.gameTick,view.world.pc34NativeTimelineFault);goto done;}}while(0)
 /* Real F0412 row: Lo/Mon Ya Bro, C1/PotionType12, actual paid symbols.
  * Plain Ya produces stamina11 and is deliberately not this fixture. */
 UI_REQUIRE(M11_GameView_OpenSpellPanel(&view)&&M11_GameView_EnterRune(&view,ordinal-1)&&
  M11_GameView_EnterRune(&view,0)&&M11_GameView_EnterRune(&view,4));
 uint32_t packed;int table;struct SpellDefinition_Compat spell;
 UI_REQUIRE(F0750_MAGIC_EncodeRuneSequence_Compat(&view.spellBuffer,&packed)&&
  F0752_MAGIC_LookupSpellInTable_Compat(packed,&table,&spell)&&spell.kind==C1_SPELL_KIND_POTION_COMPAT&&spell.type==12&&
  M11_GameView_CastSpell(&view)&&!view.world.pc34NativeTimelineFault&&view.world.gameTick==101&&
  potion.type==12&&(raw[3]&127)==12&&raw[2]==potion.power&&
  potion.power>=ordinal*40&&potion.power<=ordinal*40+15);
 int c11=0;
 for(int slot=0;slot<view.world.timeline.capacity;slot++)if(F0731_TIMELINE_NativeSlotLookup_Compat(&view.world.timeline,slot,&source,&payload)) {
  UI_REQUIRE(source.type==11&&source.priority==0&&payload.fireAtTick==100u+(unsigned)spell.disabledTicks);c11++;
 }
 UI_REQUIRE(c11==1&&!view.dm1C72StatusRedraw.sequence);
 UI_REQUIRE(inventory(&view,0)&&M11_GameView_GetV1InventorySourceSlotBoxZone(9,&x,&y,&w,&h));
 UI_REQUIRE(M11_GameView_HandlePointerButton(&view,x+w/2,33+y+h/2,M11_DM1_MOUSE_MASK_LEFT)!=M11_GAME_INPUT_IGNORED);
 (void)M11_GameView_HandlePointerButtonRelease(&view,x+w/2,33+y+h/2,M11_DM1_MOUSE_MASK_LEFT);
 for(int q=0;q<8;q++)(void)M11_GameView_PollDm1SourceCommands(&view);
 UI_REQUIRE(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view)==flask&&
  view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]==THING_NONE&&inventory(&view,1));
 if(failMode==1) {
  while(view.world.timeline.count<view.world.timeline.capacity)
   UI_REQUIRE(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&view.world,0));
 }else if(failMode==2)strcpy(view.bootAssetMd5,"00000000000000000000000000000000");
 else if(failMode==3)potion.power^=1; /* Corrupt typed mirror; never repair it in admission. */
 static struct TimelineQueue_Compat beforeQueue;beforeQueue=view.world.timeline;
 unsigned char beforeRaw[4];memcpy(beforeRaw,raw,4);struct RngState_Compat rng=view.world.masterRng;
 int soundBefore=view.audioState.lastSoundIndex;uint32_t sourceTick=view.world.gameTick;
 uint8_t iconBound=view.dm1C71IconBoundMask,iconInvisible=view.dm1C71IconInvisibleMask;
 unsigned short statistics[CHAMPION_ATTR_COUNT];
 memcpy(statistics,view.world.party.champions[1].attributes,sizeof(statistics));
 int delta=(potion.power/25)+8;delta+=delta>>1;if(oldDefense>50)delta>>=2;
 int expected;UI_REQUIRE(DM1_PC34_C72Subtract(oldDefense,-delta,&expected));
 int clicked=M11_GameView_HandlePointerButton(&view,64,54,M11_DM1_MOUSE_MASK_LEFT);
 if(failMode) {
  UI_REQUIRE(clicked==M11_GAME_INPUT_IGNORED&&view.world.pc34NativeTimelineFault&&
   !memcmp(beforeRaw,raw,4)&&!memcmp(&beforeQueue,&view.world.timeline,sizeof(beforeQueue))&&
   view.world.lifecycle.champions[1].shieldDefense==oldDefense&&view.world.gameTick==sourceTick&&
   !memcmp(&rng,&view.world.masterRng,sizeof(rng))&&view.audioState.lastSoundIndex==soundBefore&&
   !view.dm1C72StatusRedraw.sequence&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view)==flask);
  ok=1;goto done;
 }
 (void)M11_GameView_HandlePointerButtonRelease(&view,64,54,M11_DM1_MOUSE_MASK_LEFT);
 for(int q=0;q<8;q++)(void)M11_GameView_PollDm1SourceCommands(&view);
 fprintf(stderr,"C72 actual mouth clicked%d type%d power%d rawPower%d oldPower%d flag%d held%04x shield%d expected%d seq%u mask%u sound%d rng%u/%u icons%u/%u statdiff%d\n",clicked,potion.type,potion.power,raw[2],beforeRaw[2],potion.doNotDiscard,DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view),view.world.lifecycle.champions[1].shieldDefense,expected,view.dm1C72StatusRedraw.sequence,view.dm1C72StatusRedraw.championMask,view.audioState.lastSoundIndex,rng.seed,view.world.masterRng.seed,view.dm1C71IconBoundMask,view.dm1C71IconInvisibleMask,memcmp(statistics,view.world.party.champions[1].attributes,sizeof(statistics)));
 UI_REQUIRE(clicked!=M11_GAME_INPUT_IGNORED&&!view.world.pc34NativeTimelineFault&&
  potion.type==20&&(raw[3]&127)==20&&raw[2]==beforeRaw[2]&&
  (raw[3]&128u)==(beforeRaw[3]&128u)&&potion.doNotDiscard==(ordinal==6)&&
  DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view)==flask&&
  view.world.lifecycle.champions[1].shieldDefense==expected&&
  view.dm1C72StatusRedraw.sequence==1&&view.dm1C72StatusRedraw.championMask==2&&
  view.dm1C72StatusRedraw.championShieldDefense==expected&&view.dm1C72StatusRedraw.sourceTick==sourceTick&&
  view.audioState.lastSoundIndex==DM1_SND_SWALLOW&&!memcmp(&rng,&view.world.masterRng,sizeof(rng))&&
  view.dm1C71IconBoundMask==iconBound&&view.dm1C71IconInvisibleMask==iconInvisible&&
  !memcmp(statistics,view.world.party.champions[1].attributes,sizeof(statistics)));
 int c72=0;uint32_t due=sourceTick+(unsigned)(delta*delta);
 for(int slot=0;slot<view.world.timeline.capacity;slot++)if(F0731_TIMELINE_NativeSlotLookup_Compat(&view.world.timeline,slot,&source,&payload)&&source.type==72) {
  UI_REQUIRE(source.priority==1&&payload.aux1==delta&&payload.fireAtTick==due&&
   !source.c_cell&&!source.c_effect&&DM1_PC34_C72BindingMatches(&source,&payload));c72++;
 }
 UI_REQUIRE(c72==1&&DM1_PC34_C72HasShieldBorder(0,expected)==(expected!=0)&&
  !DM1_PC34_C72HasShieldBorder(-1,0)&&DM1_PC34_C72HasShieldBorder(1,-1));
 for(unsigned phase=0;phase<800&&view.world.gameTick<=due;phase++)
  UI_REQUIRE(M11_GameView_AdvanceIdleTick(&view)!=M11_GAME_INPUT_IGNORED&&!view.world.pc34NativeTimelineFault);
 UI_REQUIRE(view.world.gameTick==due+1&&view.world.lifecycle.champions[1].shieldDefense==oldDefense&&
  view.dm1C72StatusRedraw.sequence==2&&view.dm1C72StatusRedraw.sourceTick==due&&
  view.dm1C72StatusRedraw.championMask==2&&view.dm1C72StatusRedraw.championShieldDefense==oldDefense);
 ok=1;
done:
 M11_GameView_Shutdown(&view);
#undef UI_REQUIRE
 RT_CHECK(ok);return 1;
}
static int preserves_sparse_c72_source_owners(void)
{
 static ResidentTpFixture f;static struct DungeonExplosion_Compat c15[3];static unsigned char raw15[12];
 struct DM1_Event_V1 source,c14Source={0},c25Source={0};struct TimelineEvent_Compat event,c14Event={0},c25Event={0};
 struct ProjectileInstance_Compat c14Live;struct ExplosionInstance_Compat c25Live;
 struct DM1ConsumedFluxcageEventPc34_Compat consumed;unsigned char rawC14[8],saved15[12];
 struct RngState_Compat rng;int made,c25Slot=-1;uint32_t hash,hash2;static struct GameWorld_Compat clone;
 RT_CHECK(rt_init(&f,0));memset(c15,0,sizeof(c15));memset(raw15,0,sizeof(raw15));
 for(int i=0;i<3;i++){c15[i].next=THING_NONE;rt_word(raw15+4*i,THING_NONE);}
 f.things.explosions=c15;f.things.rawThingData[15]=raw15;
 f.things.explosionCount=f.things.thingCounts[15]=f.dungeon.header.thingCounts[15]=3;
 RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world)&&
  F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline,100,16));
 memset(&result,0,sizeof(result));
 RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world,&result)==1);
 for(int i=0;i<6;i++)RT_CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&f.world,0));
 RT_CHECK(rt_launch(&f)&&f.c14.eventIndex==7);
 for(int i=1;i<=6;i++)RT_CHECK(F0734_TIMELINE_NativeRemove_Compat(&f.world.timeline,i,NULL,NULL));
 for(int slot=0;slot<=7;slot+=7) {
  RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,slot,&source,&event));
  source.map_time=DM1_MAP_TIME_MAKE(event.mapIndex,1000);event.fireAtTick=1000;
  RT_CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(&f.world.timeline,slot,&source,&event,1));
 }
 f.world.projectiles.entries[0].scheduledAtTick=1000;
 RT_CHECK(DM1_PC34_C24CreateFluxcage(&f.world,1,1,0,&made)&&made);
 f.world.gameWon=1;f.world.gameTick=200;RT_CHECK(F0724_TIMELINE_Tick_Compat(&f.world.timeline,100));
 memset(&result,0,sizeof(result));RT_CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result)==1);
 consumed=f.world.pc34ConsumedFluxcages[0];RT_CHECK(consumed.owner.active);
 struct ExplosionCreateInput_Compat input={0};input.explosionType=C040_EXPLOSION_SMOKE;
 input.attack=100;input.mapIndex=1;input.mapX=input.mapY=2;input.currentTick=200;
 input.ownerKind=input.ownerIndex=input.creatorProjectileSlot=-1;
 RT_CHECK(F0887_ORCH_CreateSourceExplosion_Compat(&f.world,&input,0));
 for(int slot=0;slot<f.world.timeline.capacity;slot++)if(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,slot,&source,&event)&&source.type==25) {
  source.map_time=DM1_MAP_TIME_MAKE(1,1000);event.fireAtTick=1000;
  f.world.explosions.entries[event.aux0].scheduledAtTick=1000;
  RT_CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(&f.world.timeline,slot,&source,&event,1));c25Slot=slot;
 }
 RT_CHECK(c25Slot>=0&&F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,7,&c14Source,&c14Event)&&
  F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,c25Slot,&c25Source,&c25Event));
 c14Live=f.world.projectiles.entries[0];c25Live=f.world.explosions.entries[c25Event.aux0];
 memcpy(rawC14,f.rawC14,8);memcpy(saved15,raw15,12);rng=f.world.masterRng;
 /* The read-only admission proves actual C72 publication can be attempted;
  * these borrowed source arrays and real ownership receipts cannot change. */
 static struct TimelineQueue_Compat beforePreview;beforePreview=f.world.timeline;
 unsigned char groupsBefore[32],squaresBefore[18];unsigned short headsBefore[8],columnsBefore[7];
 struct DungeonProjectile_Compat typedC14=f.c14;struct DungeonExplosion_Compat typedC15[3];
 memcpy(groupsBefore,f.rawGroups,32);memcpy(squaresBefore,f.squares,18);
 memcpy(headsBefore,f.heads,sizeof(headsBefore));memcpy(columnsBefore,f.columns,sizeof(columnsBefore));memcpy(typedC15,c15,sizeof(typedC15));
 RT_CHECK(F0891_ORCH_WorldHash_Compat(&f.world,&hash)&&
  DM1_PC34_C72CanPublish(&f.world,0,12)&&
  F0891_ORCH_WorldHash_Compat(&f.world,&hash2)&&hash==hash2&&
  !memcmp(&beforePreview,&f.world.timeline,sizeof(beforePreview))&&!memcmp(rawC14,f.rawC14,8)&&
  !memcmp(saved15,raw15,12)&&!memcmp(groupsBefore,f.rawGroups,32)&&!memcmp(squaresBefore,f.squares,18)&&
  !memcmp(headsBefore,f.heads,sizeof(headsBefore))&&!memcmp(columnsBefore,f.columns,sizeof(columnsBefore))&&
  !memcmp(&typedC14,&f.c14,sizeof(typedC14))&&!memcmp(typedC15,c15,sizeof(typedC15))&&
  !memcmp(&consumed,&f.world.pc34ConsumedFluxcages[0],sizeof(consumed))&&
  !memcmp(&rng,&f.world.masterRng,sizeof(rng)));
 f.world.lifecycle.champions[0].shieldDefense=12; /* Actual source caller applied delta before publication. */
 memset(&result,0,sizeof(result));RT_CHECK(DM1_PC34_C72PublishApplied(&f.world,0,12));
 f.world.gameTick=344;RT_CHECK(F0724_TIMELINE_Tick_Compat(&f.world.timeline,144));memset(&result,0,sizeof(result));
 RT_CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result)==1&&
  !f.world.pc34NativeTimelineFault&&!f.world.lifecycle.champions[0].shieldDefense&&
  result.emissionCount==1&&result.emissions[0].kind==EMIT_DM1_PC34_C72_STATUS_REDRAW&&
  !memcmp(&rng,&f.world.masterRng,sizeof(rng))&&!memcmp(rawC14,f.rawC14,8)&&!memcmp(saved15,raw15,12)&&
  !memcmp(&consumed,&f.world.pc34ConsumedFluxcages[0],sizeof(consumed))&&
  !memcmp(&c14Live,&f.world.projectiles.entries[0],sizeof(c14Live))&&
  !memcmp(&c25Live,&f.world.explosions.entries[c25Event.aux0],sizeof(c25Live)));
 RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,7,&source,&event)&&
  source.map_time==c14Source.map_time&&source.type==c14Source.type&&source.priority==c14Source.priority&&
  source.b_mapX==c14Source.b_mapX&&source.b_mapY==c14Source.b_mapY&&
  source.c_cell==c14Source.c_cell&&source.c_effect==c14Source.c_effect&&!memcmp(&event,&c14Event,sizeof(event)));
 RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,c25Slot,&source,&event)&&
  source.map_time==c25Source.map_time&&source.type==c25Source.type&&source.priority==c25Source.priority&&
  source.b_mapX==c25Source.b_mapX&&source.b_mapY==c25Source.b_mapY&&
  source.c_cell==c25Source.c_cell&&source.c_effect==c25Source.c_effect&&!memcmp(&event,&c25Event,sizeof(event)));
 clone=f.world;RT_CHECK(F0891_ORCH_WorldHash_Compat(&f.world,&hash)&&
  F0891_ORCH_WorldHash_Compat(&clone,&hash2)&&hash==hash2);return 1;
}
int main(void)
{
 if(!same_time_physical_status_order()||!preserves_sparse_c72_source_owners()||!core_sparse_signed(-32768,-32768,0)||!core_sparse_signed(32767,0,1)||
  !core_sparse_signed(-32768,1,0)||!paid_mouth(1,0,0)||!paid_mouth(6,50,0)||
  !paid_mouth(6,51,0)||!paid_mouth(1,32767,0)||!paid_mouth(1,0,1)||
  !paid_mouth(1,0,2)||!paid_mouth(1,0,3))return 1;
 puts("PASS native C72 paid Ya Bro/mouth/physical expiry/status contract");return 0;
}
