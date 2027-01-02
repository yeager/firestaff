/* Native PC34 C71 source byte/event ownership and actual paid frontend.
 * Constructed source data, no native boot/original campaign pixel claim. */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_pc34_c71_native_timeline.h"
#include "dm1_pc34_c11_native_timeline.h"
#include "dm1_v1_f0267_group_physical_pc34_compat.h"
#include "m11_game_view.h"
#include "dm1_v1_resident_tp_fixture.h"
static struct GameWorld_Compat world;
static struct TickResult_Compat result;
static int setup(int capacity,int counter)
{
 memset(&world,0,sizeof(world));RT_CHECK(F0881_WORLD_InitDefault_Compat(&world,123));
 world.gameTick=100;world.party.mapIndex=world.partyMapIndex=0;
 world.magic.event71CountInvisibility=counter;world.lifecycle.status.invisibilityCount=(uint16_t)counter;
 RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&world.timeline,100,capacity));
 memset(&result,0,sizeof(result));return 1;
}
static int at(unsigned tick)
{
 RT_CHECK(tick>=world.timeline.nowTick&&F0724_TIMELINE_Tick_Compat(&world.timeline,tick-world.timeline.nowTick));
 world.gameTick=tick;memset(&result,0,sizeof(result));return 1;
}
/* MENU.C F0412: power ordinal 1 lasts 64 ticks on PC 3.4 and Amiga 3.6, and 8
 * on the editions before MEDIA720. F0326: only the later ones also hold the
 * party back after a spell or a shot. */
static int edition_case(int edition,int iigs,unsigned fireAt,int lock)
{
 struct DM1_Event_V1 source;struct TimelineEvent_Compat event;int physical;
 RT_CHECK(setup(4,0));world.dm1MeleeEdition=edition;world.iigsCreatureProfileBound=iigs;
 RT_CHECK(DM1_PC34_C71CreateInvisibility(&world,1,&result)&&
  F0735_TIMELINE_NativePeek_Compat(&world.timeline,&physical,&source,&event)&&event.fireAtTick==fireAt&&
  DM1_PC34_C71BindingMatches(&source,&event)&&at(fireAt)&&
  F0887_ORCH_DispatchTimelineEvents_Compat(&world,&result)==1&&!world.magic.event71CountInvisibility);
 world.lastProjectileDisabledMovementDirection=3;
 F0326_ORCH_DisableMovementAfterShot_Compat(&world,2);
 RT_CHECK(world.projectileDisabledMovementTicks==lock&&
  world.lastProjectileDisabledMovementDirection==(lock?2:3));
 return 1;
}
static int source_byte_and_opaque(void)
{
 struct DM1_Event_V1 source;struct TimelineEvent_Compat event;int physical;
 struct RngState_Compat rng;uint32_t hash,before;static struct GameWorld_Compat clone;
 RT_CHECK(setup(8,0)&&DM1_PC34_C71CreateInvisibility(&world,1,&result));
 RT_CHECK(world.magic.event71CountInvisibility==1&&world.lifecycle.status.invisibilityCount==1&&
  result.emissionCount==1&&result.emissions[0].kind==EMIT_DM1_PC34_C71_REDRAW&&
  F0735_TIMELINE_NativePeek_Compat(&world.timeline,&physical,&source,&event)&&event.fireAtTick==164&&
  source.type==71&&!source.priority&&!source.b_mapX&&!source.b_mapY&&!source.c_cell&&!source.c_effect);
 RT_CHECK(F0891_ORCH_WorldHash_Compat(&world,&before));
 source.priority=201;source.b_mapX=0x34;source.b_mapY=0x12;source.c_cell=0xef;source.c_effect=0xbe;
 event.aux1=0x1234;event.aux3=0xbeef;event.aux4=201;
 RT_CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(&world.timeline,physical,&source,&event,1)&&
  DM1_PC34_C71BindingMatches(&source,&event)&&F0891_ORCH_WorldHash_Compat(&world,&hash)&&hash!=before);
 clone=world;RT_CHECK(F0891_ORCH_WorldHash_Compat(&clone,&before)&&hash==before);
 RT_CHECK(at(101)&&DM1_PC34_C71CreateInvisibility(&world,1,&result)&&!result.emissionCount&&
  world.magic.event71CountInvisibility==2&&world.lifecycle.status.invisibilityCount==2);
 rng=world.masterRng;
 RT_CHECK(at(164)&&F0887_ORCH_DispatchTimelineEvents_Compat(&world,NULL)==1&&
  world.magic.event71CountInvisibility==1&&world.lifecycle.status.invisibilityCount==1&&
  !world.pc34NativeTimelineFault&&!memcmp(&rng,&world.masterRng,sizeof(rng)));
 RT_CHECK(at(165));clone=world;
 static struct TimelineQueue_Compat queue;queue=clone.timeline;
 RT_CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&clone,NULL)==-1&&clone.pc34NativeTimelineFault&&
  !memcmp(&queue,&clone.timeline,sizeof(queue))&&clone.magic.event71CountInvisibility==1);
 RT_CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&world,&result)==1&&!world.pc34NativeTimelineFault&&
  world.magic.event71CountInvisibility==0&&!world.lifecycle.status.invisibilityCount&&
  result.emissionCount==1&&result.emissions[0].kind==EMIT_DM1_PC34_C71_REDRAW&&
  result.emissions[0].payload[0]==1&&!result.emissions[0].payload[1]&&!world.timeline.count);
 /* Source byte wraps, with no UI request on either edge. A byte is not
  * the cardinality of outstanding EVENTs; never invent256 owner records. */
 RT_CHECK(setup(4,255)&&DM1_PC34_C71CreateInvisibility(&world,1,NULL)&&
  !world.magic.event71CountInvisibility&&!world.lifecycle.status.invisibilityCount&&
  F0884_ORCH_SourceInputBoundaryReady_Compat(&world));
 rng=world.masterRng;RT_CHECK(at(164)&&F0887_ORCH_DispatchTimelineEvents_Compat(&world,NULL)==1&&
  world.magic.event71CountInvisibility==255&&world.lifecycle.status.invisibilityCount==255&&
  !world.timeline.count&&!world.pc34NativeTimelineFault&&!memcmp(&rng,&world.masterRng,sizeof(rng))&&
  F0891_ORCH_WorldHash_Compat(&world,&hash));return 1;
}
static int invalid_and_capacity(void)
{
 struct DM1_Event_V1 source;struct TimelineEvent_Compat event;int physical;uint32_t hash;
 static struct TimelineQueue_Compat before;
 RT_CHECK(setup(1,0)&&DM1_PC34_C71CreateInvisibility(&world,1,&result));before=world.timeline;
 RT_CHECK(!DM1_PC34_C71CreateInvisibility(&world,1,&result)&&world.pc34NativeTimelineFault&&
  world.magic.event71CountInvisibility==1&&!memcmp(&before,&world.timeline,sizeof(before)));
 RT_CHECK(setup(4,0)&&DM1_PC34_C71CreateInvisibility(&world,1,&result));
 RT_CHECK(F0735_TIMELINE_NativePeek_Compat(&world.timeline,&physical,&source,&event));
 event.aux1=1;RT_CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(&world.timeline,physical,&source,&event,0));before=world.timeline;
 RT_CHECK(!F0884_ORCH_SourceInputBoundaryReady_Compat(&world)&&!F0891_ORCH_WorldHash_Compat(&world,&hash)&&
  F0887_ORCH_DispatchTimelineEvents_Compat(&world,&result)==-1&&world.pc34NativeTimelineFault&&
  !memcmp(&before,&world.timeline,sizeof(before)));
 RT_CHECK(setup(4,256)&&!F0884_ORCH_SourceInputBoundaryReady_Compat(&world));
 RT_CHECK(setup(4,1));world.lifecycle.status.invisibilityCount=0;
 RT_CHECK(!F0884_ORCH_SourceInputBoundaryReady_Compat(&world)&&!F0891_ORCH_WorldHash_Compat(&world,&hash));
 RT_CHECK(setup(4,0)&&DM1_PC34_C71CreateInvisibility(&world,1,&result)&&at(164));before=world.timeline;
 result.emissionCount=TICK_EMISSION_CAPACITY;
 RT_CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&world,&result)==-1&&world.pc34NativeTimelineFault&&
  world.magic.event71CountInvisibility==1&&!memcmp(&before,&world.timeline,sizeof(before)));
 return 1;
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
static int paid_invisibility(M11_GameViewState* view,int ordinal)
{
 return M11_GameView_OpenSpellPanel(view)&&M11_GameView_EnterRune(view,ordinal-1)&&
  M11_GameView_EnterRune(view,2)&&M11_GameView_EnterRune(view,1)&&
  M11_GameView_EnterRune(view,5)&&M11_GameView_CastSpell(view);
}
static int inventory(M11_GameViewState* view,int hero)
{
 int x,y,w,h;RT_CHECK(M11_GameView_GetV1StatusNameZone(hero,&x,&y,&w,&h));
 int clicked=M11_GameView_HandlePointerButton(view,x+w/2,y+h/2,M11_DM1_MOUSE_MASK_RIGHT);
 (void)M11_GameView_HandlePointerButtonRelease(view,x+w/2,y+h/2,M11_DM1_MOUSE_MASK_RIGHT);
 return clicked!=M11_GAME_INPUT_IGNORED&&view->inventoryPanelActive&&view->dm1InventoryChampionOrdinal==hero+1;
}
static int frontend_redraw_and_clock(int ordinal,int mode)
{
 static M11_GameViewState view;int ok=0;DM1_PC34_C71RedrawReceipt initial,final;
 RT_CHECK(setup((mode==1||mode==2)?2:16,0));heroes(&world,2);
 if(mode==1)RT_CHECK(DM1_PC34_C11_Schedule(&world,1,10)); /* other champion cannot be reused */
 if(mode==2)RT_CHECK(DM1_PC34_C11_Schedule(&world,0,10));
 M11_GameView_Init(&view);view.active=1;view.world=world;view.world.ownsDungeon=0;
 view.sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;strcpy(view.sourceId,"dm1");
 strcpy(view.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e");
#define UI_REQUIRE(c) do{if(!(c)){fprintf(stderr,"C71 UI fail line%d ordinal%d mode%d T%u count%d\n",__LINE__,ordinal,mode,view.world.gameTick,view.world.magic.event71CountInvisibility);goto done;}}while(0)
 UI_REQUIRE(inventory(&view,1)&&view.world.party.activeChampionIndex==0);
 if(mode==1) {
  UI_REQUIRE(M11_GameView_OpenSpellPanel(&view)&&M11_GameView_EnterRune(&view,ordinal-1)&&
   M11_GameView_EnterRune(&view,2)&&M11_GameView_EnterRune(&view,1)&&M11_GameView_EnterRune(&view,5));
  struct RngState_Compat rng=view.world.masterRng;int mana=view.world.party.champions[0].mana.current;
  UI_REQUIRE(!M11_GameView_CastSpell(&view)&&view.world.pc34NativeTimelineFault&&
   !view.world.magic.event71CountInvisibility&&view.world.gameTick==100&&
   view.world.party.champions[0].mana.current==mana&&!memcmp(&rng,&view.world.masterRng,sizeof(rng)));
  ok=1;goto done;
 }
 UI_REQUIRE(paid_invisibility(&view,ordinal)&&!view.world.pc34NativeTimelineFault&&view.world.gameTick==101&&
  view.world.magic.event71CountInvisibility==1&&view.world.lifecycle.status.invisibilityCount==1&&
  M11_GameView_GetNativeC71RedrawReceipt(&view,&initial)&&initial.oldCount==0&&initial.newCount==1&&
  initial.sourceTick==100&&initial.iconChampionMask==3&&initial.inventoryChampionOrdinal==2);
 int owners=0;uint32_t due=100u+((unsigned)(ordinal+1)<<5);
 for(int slot=0;slot<view.world.timeline.capacity;slot++) {
  struct DM1_Event_V1 source;struct TimelineEvent_Compat event;
  if(F0731_TIMELINE_NativeSlotLookup_Compat(&view.world.timeline,slot,&source,&event)&&source.type==71) {
   UI_REQUIRE(event.fireAtTick==due&&DM1_PC34_C71BindingMatches(&source,&event)&&
    !source.priority&&!source.b_mapX&&!source.b_mapY&&!source.c_cell&&!source.c_effect);owners++;
  }
 }
 UI_REQUIRE(owners==1);
 for(int i=0;i<8;i++)M11_GameView_TickAnimation(&view);
 UI_REQUIRE(view.world.magic.event71CountInvisibility==1&&
  M11_GameView_GetNativeC71RedrawReceipt(&view,&final)&&final.sequence==initial.sequence);
 UI_REQUIRE(inventory(&view,0));
 for(int phase=0;phase<230&&view.world.magic.event71CountInvisibility;phase++)
  UI_REQUIRE(M11_GameView_AdvanceIdleTick(&view)!=M11_GAME_INPUT_IGNORED&&!view.world.pc34NativeTimelineFault);
 UI_REQUIRE(!view.world.magic.event71CountInvisibility&&!view.world.lifecycle.status.invisibilityCount&&
  M11_GameView_GetNativeC71RedrawReceipt(&view,&final)&&final.sequence==initial.sequence+1&&
  final.oldCount==1&&!final.newCount&&final.sourceTick==due&&final.inventoryChampionOrdinal==1&&final.iconChampionMask==3);
 ok=1;
done:
 M11_GameView_Shutdown(&view);
#undef UI_REQUIRE
 RT_CHECK(ok);return 1;
}
/* Component UI ownership, not a claim about original GRAPHICS.DAT pixels.
 * Genuine inventory ICON requests prime material state. No cache assignment
 * or synthetic emission is used; both wrapping transitions happen through
 * paid F0412 and actual M11 clock/F0261 respectively. */
static int frontend_wrap_icon_material(void)
{
 static M11_GameViewState view;int ok=0;
 RT_CHECK(setup(16,255));heroes(&world,2);
 M11_GameView_Init(&view);view.active=1;view.world=world;view.world.ownsDungeon=0;
 view.sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;strcpy(view.sourceId,"dm1");
 strcpy(view.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e");
#define WRAP_REQUIRE(c) do{if(!(c)){fprintf(stderr,"C71 ICON wrap fail line%d T%u count%d bound%u invisible%u\n",__LINE__,view.world.gameTick,view.world.magic.event71CountInvisibility,view.dm1C71IconBoundMask,view.dm1C71IconInvisibleMask);goto done;}}while(0)
 WRAP_REQUIRE(inventory(&view,0)&&inventory(&view,1)&&view.dm1C71IconBoundMask==3&&view.dm1C71IconInvisibleMask==3);
 WRAP_REQUIRE(paid_invisibility(&view,1)&&view.world.magic.event71CountInvisibility==0&&
  !view.world.lifecycle.status.invisibilityCount&&!view.dm1C71Redraw.sequence&&
  view.dm1C71IconBoundMask==3&&view.dm1C71IconInvisibleMask==3);
 /* PANEL.C F0355:2428 resynchronizes only its actual selected ICON. */
 WRAP_REQUIRE(inventory(&view,0)&&view.dm1C71IconInvisibleMask==2);
 for(int phase=0;phase<70&&view.world.gameTick<165;phase++)
  WRAP_REQUIRE(M11_GameView_AdvanceIdleTick(&view)!=M11_GAME_INPUT_IGNORED&&!view.world.pc34NativeTimelineFault);
 WRAP_REQUIRE(view.world.gameTick==165&&view.world.magic.event71CountInvisibility==255&&
  view.world.lifecycle.status.invisibilityCount==255&&!view.dm1C71Redraw.sequence&&
  view.dm1C71IconBoundMask==3&&view.dm1C71IconInvisibleMask==2);
 /* Closing and genuinely reopening the same inventory reaches its next
  * ICON owner; host frame rendering alone must not make this transition. */
 WRAP_REQUIRE(!M11_GameView_ToggleInventoryPanel(&view)&&inventory(&view,0)&&
  view.dm1C71IconInvisibleMask==3);
 ok=1;
done:
 M11_GameView_Shutdown(&view);
#undef WRAP_REQUIRE
 RT_CHECK(ok);return 1;
}
static int frontend_same_time_redraw_value(void)
{
 static M11_GameViewState view;int ok=0;
 RT_CHECK(setup(16,255));heroes(&world,2);
 /* Actual source producers establish byte1 and TWO same-time owners.
  * The byte is not the number of pending EVENTs. */
 RT_CHECK(DM1_PC34_C71CreateInvisibility(&world,1,NULL)&&
  DM1_PC34_C71CreateInvisibility(&world,1,&result)&&world.magic.event71CountInvisibility==1);
 M11_GameView_Init(&view);view.active=1;view.world=world;view.world.ownsDungeon=0;
 view.sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;strcpy(view.sourceId,"dm1");
 strcpy(view.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e");
#define SAME_REQUIRE(c) do{if(!(c)){fprintf(stderr,"C71 same-time fail line%d T%u count%d invisible%u\n",__LINE__,view.world.gameTick,view.world.magic.event71CountInvisibility,view.dm1C71IconInvisibleMask);goto done;}}while(0)
 SAME_REQUIRE(inventory(&view,0)&&inventory(&view,1)&&view.dm1C71IconInvisibleMask==3);
 for(int phase=0;phase<65&&view.world.gameTick<165;phase++)
  SAME_REQUIRE(M11_GameView_AdvanceIdleTick(&view)!=M11_GAME_INPUT_IGNORED&&!view.world.pc34NativeTimelineFault);
 /* The first actual pop drew visible material at byte0. The next actual
  * pop wraps to255 without ICON; a deferred host consumer must not replace
  * the first source redraw's value with the phase's final World byte. */
 SAME_REQUIRE(view.world.gameTick==165&&!view.world.timeline.count&&
  view.world.magic.event71CountInvisibility==255&&view.world.lifecycle.status.invisibilityCount==255&&
  view.dm1C71Redraw.sequence==1&&view.dm1C71Redraw.oldCount==1&&!view.dm1C71Redraw.newCount&&
  view.dm1C71Redraw.sourceTick==164&&view.dm1C71IconBoundMask==3&&!view.dm1C71IconInvisibleMask);
 ok=1;
done:
 M11_GameView_Shutdown(&view);
#undef SAME_REQUIRE
 RT_CHECK(ok);return 1;
}
static int preserves_sparse_c71_source_owners(void)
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
 /* The combined preview runs actual C71/F0330 only on a heap World copy;
  * these borrowed source arrays and real ownership receipts cannot change. */
 static struct TimelineQueue_Compat beforePreview;beforePreview=f.world.timeline;
 unsigned char groupsBefore[32],squaresBefore[18];unsigned short headsBefore[8],columnsBefore[7];
 struct DungeonProjectile_Compat typedC14=f.c14;struct DungeonExplosion_Compat typedC15[3];
 memcpy(groupsBefore,f.rawGroups,32);memcpy(squaresBefore,f.squares,18);
 memcpy(headsBefore,f.heads,sizeof(headsBefore));memcpy(columnsBefore,f.columns,sizeof(columnsBefore));memcpy(typedC15,c15,sizeof(typedC15));
 RT_CHECK(F0891_ORCH_WorldHash_Compat(&f.world,&hash)&&
  DM1_PC34_C71CanCast(&f.world,1,0,60)&&
  F0891_ORCH_WorldHash_Compat(&f.world,&hash2)&&hash==hash2&&
  !memcmp(&beforePreview,&f.world.timeline,sizeof(beforePreview))&&!memcmp(rawC14,f.rawC14,8)&&
  !memcmp(saved15,raw15,12)&&!memcmp(groupsBefore,f.rawGroups,32)&&!memcmp(squaresBefore,f.squares,18)&&
  !memcmp(headsBefore,f.heads,sizeof(headsBefore))&&!memcmp(columnsBefore,f.columns,sizeof(columnsBefore))&&
  !memcmp(&typedC14,&f.c14,sizeof(typedC14))&&!memcmp(typedC15,c15,sizeof(typedC15))&&
  !memcmp(&consumed,&f.world.pc34ConsumedFluxcages[0],sizeof(consumed))&&
  !memcmp(&rng,&f.world.masterRng,sizeof(rng)));
 memset(&result,0,sizeof(result));RT_CHECK(DM1_PC34_C71CreateInvisibility(&f.world,1,&result));
 f.world.gameTick=264;RT_CHECK(F0724_TIMELINE_Tick_Compat(&f.world.timeline,64));memset(&result,0,sizeof(result));
 RT_CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result)==1&&
  !f.world.pc34NativeTimelineFault&&!f.world.magic.event71CountInvisibility&&!f.world.lifecycle.status.invisibilityCount&&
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
static int native_frontend_visibility(int seeInvisible)
{
 static M11_GameViewState view;static struct DungeonDatState_Compat dungeon;
 static struct DungeonThings_Compat things;static struct DungeonMapDesc_Compat map;
 static struct DungeonMapTiles_Compat tiles;static struct DungeonGroup_Compat group;
 static unsigned char squares[15],rawGroup[16];static unsigned short columns[5],heads[4];
 struct DM1CreatureInfo_Compat info;int ok=0,invisibleQueries=0,visibleAfter=0,sawInitialC37=0;
 RT_CHECK(setup(32,0));heroes(&world,1);
 memset(&dungeon,0,sizeof(dungeon));memset(&things,0,sizeof(things));memset(&map,0,sizeof(map));
 memset(&tiles,0,sizeof(tiles));memset(&group,0,sizeof(group));memset(rawGroup,0,sizeof(rawGroup));
 memset(columns,0,sizeof(columns));memset(squares,DUNGEON_ELEMENT_WALL<<5,sizeof(squares));
 for(int i=0;i<4;i++)heads[i]=THING_NONE;
 squares[4]=(DUNGEON_ELEMENT_CORRIDOR<<5)|DUNGEON_SQUARE_MASK_THING_LIST;
 squares[7]=(DUNGEON_ELEMENT_PIT<<5)|8; /* Real open pit: view passes, Screamer cannot step. */
 squares[10]=DUNGEON_ELEMENT_CORRIDOR<<5;
 dungeon.loaded=dungeon.tilesLoaded=things.loaded=1;dungeon.header.mapCount=1;
 dungeon.maps=&map;dungeon.tiles=&tiles;map.width=5;map.height=3;map.difficulty=0;
 map.creatureTypeCount=1;map.allowedCreatureTypes[0]=seeInvisible?CREATURE_TYPE_BLACK_FLAME:CREATURE_TYPE_SCREAMER;
 tiles.squareData=squares;tiles.squareCount=15;
 dungeon.columnsCumulativeSquareFirstThingCount=columns;dungeon.dungeonColumnCount=5;
 for(int i=2;i<5;i++)columns[i]=1;
 dungeon.header.squareFirstThingCount=things.squareFirstThingCount=4;things.squareFirstThings=heads;
 heads[0]=THING_TYPE_GROUP<<10;things.groups=&group;things.groupCount=things.thingCounts[4]=dungeon.header.thingCounts[4]=1;
 things.rawThingData[4]=rawGroup;group.next=group.slot=THING_ENDOFLIST;
 group.creatureType=map.allowedCreatureTypes[0];group.cells=255;group.direction=1;group.health[0]=100;
 rt_word(rawGroup,group.next);rt_word(rawGroup+2,group.slot);rawGroup[4]=group.creatureType;
 rawGroup[5]=group.cells;rt_word(rawGroup+6,100);rt_word(rawGroup+14,1u<<8);
 world.dungeon=&dungeon;world.things=&things;world.ownsDungeon=0;
 world.party.mapX=3;world.party.mapY=1;world.party.direction=3;world.party.champions[0].direction=3;
 RT_CHECK(F0890d_ORCH_GetCreatureInfoForWorld_Compat(&world,group.creatureType,&info)&&
  ((info.attributes&DM1_ATTR_SEE_INVISIBLE)!=0)==seeInvisible);
 if(!seeInvisible)RT_CHECK((info.attributes&DM1_ATTR_SIDE_ATTACK)&&!(info.attributes&DM1_ATTR_LEVITATION));
 RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&world));memset(&result,0,sizeof(result));
 RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&world,&result)==1);
 /* The actual C37 is sparse, with a genuine physical free-list history. */
 for(int i=0;i<7;i++)RT_CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&world,0));
 RT_CHECK(F0739_TIMELINE_NativeDeleteGroupEventsF0181_Compat(&world.timeline,0,1,1)==1);
 RT_CHECK(F0734_TIMELINE_NativeRemove_Compat(&world.timeline,7,NULL,NULL));
 RT_CHECK(F0180_DM1_GROUP_StartWanderingOnLoadedChain_Compat(&world,THING_TYPE_GROUP<<10,0,1,1));
 for(int slot=1;slot<=6;slot++)RT_CHECK(F0734_TIMELINE_NativeRemove_Compat(&world.timeline,slot,NULL,NULL));
 struct DM1_Event_V1 firstC37;struct TimelineEvent_Compat firstPayload;
 RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&world.timeline,7,&firstC37,&firstPayload)&&
  firstC37.type==37&&firstPayload.fireAtTick==101&&7>world.timeline.count);
 M11_GameView_Init(&view);view.active=1;view.world=world;view.world.ownsDungeon=0;
 view.sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;strcpy(view.sourceId,"dm1");
 strcpy(view.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e");
#define V_REQUIRE(c) do{if(!(c)){fprintf(stderr,"C71 visibility fail line%d see%d T%u count%d observed%llu/%d/dist%d pose%d,%d\n",__LINE__,seeInvisible,view.world.gameTick,view.world.magic.event71CountInvisibility,(unsigned long long)view.world.pc34C71Visibility.sequence,view.world.pc34C71Visibility.invisibilityCount,view.world.pc34C71Visibility.distance,view.world.pc34C71Visibility.fromX,view.world.pc34C71Visibility.fromY);goto done;}}while(0)
 V_REQUIRE(paid_invisibility(&view,1)&&view.world.magic.event71CountInvisibility==1&&!view.world.pc34NativeTimelineFault);
 uint64_t previous=0;
 for(int phase=0;phase<360;phase++) {
  V_REQUIRE(M11_GameView_AdvanceIdleTick(&view)!=M11_GAME_INPUT_IGNORED&&!view.world.pc34NativeTimelineFault);
  const DM1_PC34_C71VisibilityReceipt* observed=&view.world.pc34C71Visibility;
  if(observed->sequence==previous)continue;
  previous=observed->sequence;
  fprintf(stderr,"C71 actual visibility source group%d to%d,%d event%d tick%u RNG%u->%u\n",observed->groupIndex,observed->toX,observed->toY,observed->eventType,observed->sourceTick,observed->rngBefore,observed->rngAfter);
  V_REQUIRE(observed->groupIndex==0&&observed->toX==3&&observed->toY==1&&
   observed->eventType>=29&&observed->eventType<=41);
  if(observed->eventType==37)sawInitialC37=1;
  if(observed->invisibilityCount) {
   V_REQUIRE(observed->invisibilityCount==1&&observed->fromX==1&&observed->fromY==1);
   if(seeInvisible) {V_REQUIRE(observed->distance==2);invisibleQueries++;break;}
   /* GROUP.C F0200:1381,1394: range -10 is compared as an unsigned word,
    * so PC 3.4 creatures still see an invisible party, without a draw. */
   V_REQUIRE(observed->distance==2);invisibleQueries++;visibleAfter=1;
   V_REQUIRE(observed->rngAfter==observed->rngBefore);break;
  }else if(!seeInvisible&&observed->distance==2) {visibleAfter=1;break;}
  if(!seeInvisible)V_REQUIRE(F0511_DUNGEON_GetSquareFirstThing_Compat(&dungeon,&things,0,1,1)==(THING_TYPE_GROUP<<10)&&
   squares[7]==((DUNGEON_ELEMENT_PIT<<5)|8)&&view.world.party.mapX==3&&view.world.party.mapY==1);
 }
 V_REQUIRE(sawInitialC37&&invisibleQueries>0&&(seeInvisible||visibleAfter));ok=1;
done:
 M11_GameView_Shutdown(&view);
#undef V_REQUIRE
 RT_CHECK(ok);return 1;
}
int main(void)
{
 if(!edition_case(DM1_MELEE_EDITION_UNKNOWN,0,164,4)||!edition_case(DM1_MELEE_EDITION_AMIGA36,0,164,4)||
  !edition_case(DM1_MELEE_EDITION_ATARI_AMIGA2,0,108,0)||!edition_case(DM1_MELEE_EDITION_FMTOWNS,0,108,0)||
  !edition_case(DM1_MELEE_EDITION_UNKNOWN,1,108,0)||!frontend_same_time_redraw_value()||!frontend_wrap_icon_material()||!native_frontend_visibility(0)||!native_frontend_visibility(1)||!preserves_sparse_c71_source_owners()||!source_byte_and_opaque()||!invalid_and_capacity()||!frontend_redraw_and_clock(1,0)||
  !frontend_redraw_and_clock(6,0)||!frontend_redraw_and_clock(1,1)||!frontend_redraw_and_clock(1,2))return 1;
 puts("PASS native C71 source byte/opaque ownership and paid frontend redraw/clock");return 0;
}
