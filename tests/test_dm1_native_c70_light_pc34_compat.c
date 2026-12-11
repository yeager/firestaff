/* Native source C70/F0404/F0257/F0261, constructed source fixtures.
 * No ordinary native boot or original-media campaign parity claim. */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_pc34_c70_native_timeline.h"
#include "dm1_pc34_c11_native_timeline.h"
#include "dm1_v1_viewport_3d_pc34_compat.h"
#include "m11_game_view.h"
#include "dm1_v1_action_xp_graphic560_pc34_compat.h"
#include "dm1_v1_resident_tp_fixture.h"
static struct GameWorld_Compat world;
static struct TickResult_Compat result;
static int setup(int capacity)
{
 RT_CHECK(F0881_WORLD_InitDefault_Compat(&world,123));world.gameTick=100;
 world.partyMapIndex=world.party.mapIndex=0;
 RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&world.timeline,100,capacity));
 memset(&result,0,sizeof(result));return 1;
}
static int at(unsigned tick)
{
 RT_CHECK(F0724_TIMELINE_Tick_Compat(&world.timeline,tick-world.timeline.nowTick));
 world.gameTick=tick;memset(&result,0,sizeof(result));return 1;
}
static int chain(int power,int initial,int delta)
{
 struct DM1_Event_V1 source;struct TimelineEvent_Compat payload;struct RngState_Compat rng;
 int physical;uint32_t hash,beforeOpaque;static struct GameWorld_Compat copy;
 RT_CHECK(setup(8));world.magic.magicalLightAmount=initial;rng=world.masterRng;
 RT_CHECK(DM1_PC34_C70CanCreate(&world,power,1)&&DM1_PC34_C70CreateLightEvent(&world,power,1,&result)&&
  result.emissionCount==1&&result.emissions[0].kind==EMIT_DM1_PC34_C70_PALETTE_REFRESH);
 RT_CHECK(F0735_TIMELINE_NativePeek_Compat(&world.timeline,&physical,&source,&payload)&&
  source.type==70&&!source.priority&&!source.c_cell&&!source.c_effect&&DM1_PC34_C70BindingMatches(&source,&payload));
 RT_CHECK(F0891_ORCH_WorldHash_Compat(&world,&beforeOpaque));
 source.priority=73;source.c_cell=0xef;source.c_effect=0xbe;payload.aux2=73;payload.aux3=0xbeef;
 RT_CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(&world.timeline,physical,&source,&payload,1)&&
  F0891_ORCH_WorldHash_Compat(&world,&hash)&&hash!=beforeOpaque);
 copy=world;RT_CHECK(F0891_ORCH_WorldHash_Compat(&copy,&beforeOpaque)&&beforeOpaque==hash);
 /* Move current party without changing this opaque old-map EVENT. */
 world.partyMapIndex=world.party.mapIndex=1;
 RT_CHECK(at(200)&&F0887_ORCH_DispatchTimelineEvents_Compat(&world,&result)==1&&
  world.magic.magicalLightAmount==initial+delta&&!world.pc34NativeTimelineFault&&
  result.emissionCount==1&&result.emissions[0].kind==EMIT_DM1_PC34_C70_PALETTE_REFRESH&&
  result.emissions[0].payload[0]==1&&!memcmp(&rng,&world.masterRng,sizeof(rng)));
 if(power>1||power<-1) {
  RT_CHECK(F0735_TIMELINE_NativePeek_Compat(&world.timeline,&physical,&source,&payload)&&
   source.map_time==DM1_MAP_TIME_MAKE(1,204)&&!source.priority&&!source.c_cell&&!source.c_effect&&
   payload.aux0==(power<0?power+1:power-1)&&!payload.aux2&&!payload.aux3);
 }else RT_CHECK(!world.timeline.count);
 RT_CHECK(F0884_ORCH_SourceInputBoundaryReady_Compat(&world)&&F0891_ORCH_WorldHash_Compat(&world,&hash));
 return 1;
}
static int invalid_and_capacity(void)
{
 struct DM1_Event_V1 source;struct TimelineEvent_Compat payload;int physical;
 static struct TimelineQueue_Compat before;struct RngState_Compat rng;int amount;
 RT_CHECK(setup(1));RT_CHECK(DM1_PC34_C70CreateLightEvent(&world,-2,1,&result));before=world.timeline;
 rng=world.masterRng;amount=world.magic.magicalLightAmount;
 RT_CHECK(!DM1_PC34_C70CanCreate(&world,2,1)&&!DM1_PC34_C70CreateLightEvent(&world,2,1,&result)&&
  world.pc34NativeTimelineFault&&!memcmp(&before,&world.timeline,sizeof(before))&&
  amount==world.magic.magicalLightAmount&&!memcmp(&rng,&world.masterRng,sizeof(rng)));
 RT_CHECK(setup(4)&&DM1_PC34_C70CreateLightEvent(&world,2,100,&result));
 RT_CHECK(F0735_TIMELINE_NativePeek_Compat(&world.timeline,&physical,&source,&payload));
 source.b_mapX=16;payload.aux0=16;RT_CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(&world.timeline,physical,&source,&payload,0));
 before=world.timeline;rng=world.masterRng;uint32_t rejectedHash;
 RT_CHECK(!F0891_ORCH_WorldHash_Compat(&world,&rejectedHash)&&!F0884_ORCH_SourceInputBoundaryReady_Compat(&world)&&
  F0887_ORCH_DispatchTimelineEvents_Compat(&world,&result)==-1&&world.pc34NativeTimelineFault&&
  !memcmp(&before,&world.timeline,sizeof(before))&&!memcmp(&rng,&world.masterRng,sizeof(rng)));
 for(int full=0;full<2;full++) {
  RT_CHECK(setup(2)&&DM1_PC34_C70CreateLightEvent(&world,2,1,&result)&&at(101));before=world.timeline;
  result.emissionCount=full?TICK_EMISSION_CAPACITY:0;
  RT_CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&world,full?&result:NULL)==-1&&
   world.pc34NativeTimelineFault&&!memcmp(&before,&world.timeline,sizeof(before)));
 }
 int next,weaker;
 RT_CHECK(DM1_PC34_C70Plan(1,32767,&next,&weaker)&&next==-32764&&!weaker);
 RT_CHECK(DM1_PC34_C70Plan(-1,-32768,&next,&weaker)&&next==32763&&!weaker);
 RT_CHECK(!DM1_PC34_C70Plan(-32768,0,&next,&weaker)&&!DM1_PC34_C70Plan(16,0,&next,&weaker));
 RT_CHECK(!DM1_PC34_C70PackNew(2,4,0xfffffeu,0,&source,&payload));return 1;
}
/* F0881 starts leader=-1; these one-champion constructors select hero0
 * before any public UI input, never write panel/caster/dispatch caches. */
static int m11_light_pointer(int known,int full)
{
 static M11_GameViewState view;static struct DungeonThings_Compat things;
 static struct DungeonWeapon_Compat staff;static unsigned char raw[4];
 struct RngState_Compat rng;struct PartyState_Compat before;
 struct DM1_Event_V1 source;struct TimelineEvent_Compat payload;int physical,ok=0;
 int x,y,w,h;unsigned char actions[3];
 RT_CHECK(setup(full==1?1:full==2?2:8));world.party.championCount=1;world.party.activeChampionIndex=0;
 struct ChampionState_Compat* hero=&world.party.champions[0];hero->present=1;
 hero->hp.current=hero->hp.maximum=100;hero->stamina.current=hero->stamina.maximum=100;
 hero->food=hero->water=-1;hero->direction=world.party.direction=1;
 for(int i=0;i<CHAMPION_SLOT_COUNT;i++)hero->inventory[i]=THING_NONE;
 hero->inventory[CHAMPION_SLOT_ACTION_HAND]=0x1400;
 memset(&things,0,sizeof(things));memset(&staff,0,sizeof(staff));
 staff.next=THING_ENDOFLIST;staff.type=37;staff.chargeCount=2;
 rt_word(raw,THING_ENDOFLIST);rt_word(raw+2,37|(2u<<10));
 things.loaded=1;things.weapons=&staff;things.weaponCount=things.thingCounts[5]=1;things.rawThingData[5]=raw;
 world.things=&things;
 if(full)RT_CHECK(DM1_PC34_C70CreateLightEvent(&world,1,100,&result));
 M11_GameView_Init(&view);view.active=1;view.world=world;view.world.ownsDungeon=0;
 view.sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;strcpy(view.sourceId,"dm1");
 strcpy(view.bootAssetMd5,known?"fa6b1aa29e191418713bf2cda93d962e":"unknown");
#define UI_REQUIRE(c) do{if(!(c)){fprintf(stderr,"C70 pointer fail %d\n",__LINE__);goto done;}}while(0)
 UI_REQUIRE(M11_GameView_GetV1ActionIconCellZone(0,&x,&y,&w,&h));
 UI_REQUIRE(M11_GameView_HandlePointerButton(&view,x+w/2,y+h/2,M11_DM1_MOUSE_MASK_LEFT)==M11_GAME_INPUT_REDRAW);
 (void)M11_GameView_HandlePointerButtonRelease(&view,x+w/2,y+h/2,M11_DM1_MOUSE_MASK_LEFT);
 UI_REQUIRE(M11_GameView_GetActingActionIndices(&view,actions)&&actions[1]==DM1_ACTION_LIGHT&&
  M11_GameView_GetV1ActionMenuRowZone(1,&x,&y,&w,&h));
 before=view.world.party;rng=view.world.masterRng;
 (void)M11_GameView_HandlePointerButton(&view,x+w/2,y+h/2,M11_DM1_MOUSE_MASK_LEFT);
 (void)M11_GameView_HandlePointerButtonRelease(&view,x+w/2,y+h/2,M11_DM1_MOUSE_MASK_LEFT);
 if(!known||full) {
  UI_REQUIRE(view.world.pc34NativeTimelineFault&&view.world.gameTick==100&&staff.chargeCount==2&&
   !memcmp(&before,&view.world.party,sizeof(before))&&!memcmp(&rng,&view.world.masterRng,sizeof(rng)));
 }else {
  UI_REQUIRE(!view.world.pc34NativeTimelineFault&&view.world.gameTick==101&&staff.chargeCount==1&&
   view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]==0x1400&&
   view.world.magic.magicalLightAmount==12&&view.dm1ViewportPresentedPaletteIndex==-1&&
   F0735_TIMELINE_NativePeek_Compat(&view.world.timeline,&physical,&source,&payload));
  /* C11 may precede C70; inspect physical owners, never compact positions. */
  int owners=0;
  for(int slot=0;slot<view.world.timeline.capacity;slot++)if(F0731_TIMELINE_NativeSlotLookup_Compat(&view.world.timeline,slot,&source,&payload)&&source.type==70) {
   UI_REQUIRE(payload.aux0==-2&&payload.fireAtTick==2600&&DM1_PC34_C70BindingMatches(&source,&payload));owners++;
  }
  UI_REQUIRE(owners==1);
 }
 ok=1;
done:
 M11_GameView_Shutdown(&view);
#undef UI_REQUIRE
 RT_CHECK(ok);return 1;
}
static int m11_paid_light_spell(int type,int mode,int ordinal)
{
 static M11_GameViewState view;struct SpellDefinition_Compat spell;
 struct DM1_Event_V1 source;struct TimelineEvent_Compat payload;
 int table=-1,power,ticks,ok=0;
 RT_CHECK(setup(mode==1?1:mode>=3?2:8));world.party.championCount=1;world.party.activeChampionIndex=0;
 struct ChampionState_Compat* hero=&world.party.champions[0];hero->present=1;
 hero->hp.current=hero->hp.maximum=100;hero->mana.current=hero->mana.maximum=100;
 hero->stamina.current=hero->stamina.maximum=100;hero->food=hero->water=-1;
 for(int i=0;i<CHAMPION_SLOT_COUNT;i++)hero->inventory[i]=THING_NONE;
 for(int i=0;i<CHAMPION_ATTR_COUNT;i++)hero->attributes[i]=100;
 /* Controlled constructor stats, not a natural-resource campaign run. */
 for(int i=0;i<20;i++)world.lifecycle.champions[0].skills20[i].experience=10000000;
 for(int i=0;i<SPELL_TABLE_SIZE;i++)if(F0752b_MAGIC_LookupSpellByTableIndex_Compat(i,&spell)&&
  spell.kind==C3_SPELL_KIND_OTHER_COMPAT&&spell.type==type){table=i;break;}
 RT_CHECK(table>=0&&DM1_PC34_C70SpellParameters(type,ordinal,&power,&ticks));
 if(mode==1||mode==4)RT_CHECK(DM1_PC34_C70CreateLightEvent(&world,1,100,&result));
 /* Real pending C11 constructor boundary; spell casting is the permitted
  * caller during a weapon-action lock. No idle/offered action menu is made. */
 if(mode==3)RT_CHECK(DM1_PC34_C11_Schedule(&world,0,10));
 M11_GameView_Init(&view);view.active=1;view.world=world;view.world.ownsDungeon=0;
 view.sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;strcpy(view.sourceId,"dm1");
 strcpy(view.bootAssetMd5,mode==2?"unknown":"fa6b1aa29e191418713bf2cda93d962e");
#define SPELL_REQUIRE(c) do{if(!(c)){fprintf(stderr,"C70 paid spell fail %d type%d\n",__LINE__,type);goto done;}}while(0)
 SPELL_REQUIRE(M11_GameView_OpenSpellPanel(&view));
 if(mode==2) {
  struct RngState_Compat rng=view.world.masterRng;
  SPELL_REQUIRE(!M11_GameView_EnterRune(&view,0)&&view.world.pc34NativeTimelineFault&&
   view.world.party.champions[0].mana.current==100&&!view.spellBuffer.runeCount&&
   !memcmp(&rng,&view.world.masterRng,sizeof(rng)));
  ok=1;goto done;
 }
 SPELL_REQUIRE(M11_GameView_EnterRune(&view,ordinal-1));
 for(int step=1;step<4;step++) {
  unsigned rune=((unsigned)spell.symbolsPacked>>(8*(3-step)))&255u;
  if(!rune)break;
  SPELL_REQUIRE(rune>=96u+6u*(unsigned)step&&rune<102u+6u*(unsigned)step&&
   M11_GameView_EnterRune(&view,(int)rune-96-6*step));
 }
 int paidMana=view.world.party.champions[0].mana.current;
 if(mode==1||mode==4) {
  struct RngState_Compat rng=view.world.masterRng;
  SPELL_REQUIRE(!M11_GameView_CastSpell(&view)&&view.world.pc34NativeTimelineFault&&
   view.world.gameTick==100&&view.world.party.champions[0].mana.current==paidMana&&
   !memcmp(&rng,&view.world.masterRng,sizeof(rng)));
  ok=1;goto done;
 }
 SPELL_REQUIRE(paidMana<100&&M11_GameView_CastSpell(&view)&&!view.world.pc34NativeTimelineFault&&
  view.world.gameTick==101&&view.world.party.champions[0].mana.current==paidMana);
 int owners=0;
 for(int slot=0;slot<view.world.timeline.capacity;slot++)if(F0731_TIMELINE_NativeSlotLookup_Compat(&view.world.timeline,slot,&source,&payload)&&source.type==70) {
  SPELL_REQUIRE(payload.aux0==power&&payload.fireAtTick==100u+(unsigned)ticks&&
   DM1_PC34_C70BindingMatches(&source,&payload));owners++;
 }
 SPELL_REQUIRE(owners==1);
 if(mode==3) {
  int locks=0;uint32_t expected=100u+(unsigned)spell.disabledTicks;
  expected=expected>=110u?expected+5u:110u+((unsigned)spell.disabledTicks>>1);
  for(int slot=0;slot<view.world.timeline.capacity;slot++)if(F0731_TIMELINE_NativeSlotLookup_Compat(&view.world.timeline,slot,&source,&payload)&&source.type==11) {
   SPELL_REQUIRE(slot==0&&source.priority==0&&payload.fireAtTick==expected);locks++;
  }
  SPELL_REQUIRE(locks==1&&view.world.timeline.count==2);
 }
 if(ordinal==6)SPELL_REQUIRE(view.world.magic.magicalLightAmount==(type==0?94:type==1?-51:59));
 ok=1;
done:
 M11_GameView_Shutdown(&view);
#undef SPELL_REQUIRE
 RT_CHECK(ok);return 1;
}
static int preserves_sparse_source_owners(void)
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
 /* The combined preview runs actual C70/F0330 only on a heap World copy;
  * these borrowed source arrays and real ownership receipts cannot change. */
 static struct TimelineQueue_Compat beforePreview;beforePreview=f.world.timeline;
 unsigned char groupsBefore[32],squaresBefore[18];unsigned short headsBefore[8],columnsBefore[7];
 struct DungeonProjectile_Compat typedC14=f.c14;struct DungeonExplosion_Compat typedC15[3];
 memcpy(groupsBefore,f.rawGroups,32);memcpy(squaresBefore,f.squares,18);
 memcpy(headsBefore,f.heads,sizeof(headsBefore));memcpy(columnsBefore,f.columns,sizeof(columnsBefore));memcpy(typedC15,c15,sizeof(typedC15));
 RT_CHECK(F0891_ORCH_WorldHash_Compat(&f.world,&hash)&&
  DM1_PC34_C70CanCreateWithActionDisable(&f.world,-2,1,0,60)&&
  F0891_ORCH_WorldHash_Compat(&f.world,&hash2)&&hash==hash2&&
  !memcmp(&beforePreview,&f.world.timeline,sizeof(beforePreview))&&!memcmp(rawC14,f.rawC14,8)&&
  !memcmp(saved15,raw15,12)&&!memcmp(groupsBefore,f.rawGroups,32)&&!memcmp(squaresBefore,f.squares,18)&&
  !memcmp(headsBefore,f.heads,sizeof(headsBefore))&&!memcmp(columnsBefore,f.columns,sizeof(columnsBefore))&&
  !memcmp(&typedC14,&f.c14,sizeof(typedC14))&&!memcmp(typedC15,c15,sizeof(typedC15))&&
  !memcmp(&consumed,&f.world.pc34ConsumedFluxcages[0],sizeof(consumed))&&
  !memcmp(&rng,&f.world.masterRng,sizeof(rng)));
 memset(&result,0,sizeof(result));RT_CHECK(DM1_PC34_C70CreateLightEvent(&f.world,-2,1,&result));
 f.world.gameTick=201;RT_CHECK(F0724_TIMELINE_Tick_Compat(&f.world.timeline,1));memset(&result,0,sizeof(result));
 RT_CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result)==1&&
  !f.world.pc34NativeTimelineFault&&f.world.magic.magicalLightAmount==-7&&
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
static int m11_rune_boundary(int malformed)
{
 static M11_GameViewState view;struct DM1_Event_V1 source;struct TimelineEvent_Compat event;
 int physical,ok;RT_CHECK(setup(8));world.party.championCount=1;world.party.activeChampionIndex=0;
 world.party.champions[0].present=1;world.party.champions[0].hp.current=100;
 world.party.champions[0].mana.current=world.party.champions[0].mana.maximum=100;
 RT_CHECK(DM1_PC34_C70CreateLightEvent(&world,2,100,&result));
 M11_GameView_Init(&view);view.active=1;view.world=world;view.world.ownsDungeon=0;
 view.sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;strcpy(view.sourceId,"dm1");
 strcpy(view.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e");
 int opened=M11_GameView_OpenSpellPanel(&view);
 ok=opened&&view.spellPanelOpen&&view.dm1SpellCasting.magicCasterIndex==0;
 if(!ok)fprintf(stderr,"C70 rune precondition malformed%d opened%d active%d dead%d candidate%d leader%d caster%d count%d heroPresent%d HP%u panel%d source%s profile%s fault%d\n",
  malformed,opened,view.active,view.partyDead,view.candidateMirrorPanelActive,view.world.party.activeChampionIndex,
  view.dm1SpellCasting.magicCasterIndex,view.world.party.championCount,view.world.party.champions[0].present,
  view.world.party.champions[0].hp.current,view.spellPanelOpen,view.sourceId,view.bootAssetMd5,view.world.pc34NativeTimelineFault);
 if(malformed) {
  ok=ok&&F0735_TIMELINE_NativePeek_Compat(&view.world.timeline,&physical,&source,&event);
  source.b_mapX=16;event.aux0=16;
  ok=ok&&F0737_TIMELINE_NativeUpdateSlot_Compat(&view.world.timeline,physical,&source,&event,0);
 }else view.world.pc34NativeTimelineFault=1;
 struct RngState_Compat rng=view.world.masterRng;
 static struct TimelineQueue_Compat before;before=view.world.timeline;
 int entered=ok?M11_GameView_EnterRune(&view,0):-1;
 ok=ok&&!entered&&view.world.party.champions[0].mana.current==100&&
  !view.spellBuffer.runeCount&&!memcmp(&rng,&view.world.masterRng,sizeof(rng))&&
  !memcmp(&before,&view.world.timeline,sizeof(before));
 if(!ok)fprintf(stderr,"C70 rune boundary malformed%d opened%d entered%d leader%d caster%d mana%u runes%d fault%d ready%d\n",
  malformed,opened,entered,view.world.party.activeChampionIndex,view.dm1SpellCasting.magicCasterIndex,
  view.world.party.champions[0].mana.current,view.spellBuffer.runeCount,view.world.pc34NativeTimelineFault,
  F0884_ORCH_SourceInputBoundaryReady_Compat(&view.world));
 M11_GameView_Shutdown(&view);RT_CHECK(ok);return 1;
}
/* Component presentation boundary: our own synthetic aperture/framebuffer
 * goes through the real F0097 presenter. This is neither full M11 Draw nor
 * evidence about original asset pixels. Only production code writes G2123. */
static int m11_palette_expiry_consumer(int power)
{
 static M11_GameViewState view;static struct DungeonDatState_Compat dungeon;
 static struct DungeonThings_Compat things;static struct DungeonMapDesc_Compat map;
 static struct DungeonMapTiles_Compat tiles;static unsigned char squares[3];
 static unsigned short columns[3],heads[4];
 static uint8_t aperture[DM1_VIEWPORT_WIDTH*DM1_VIEWPORT_HEIGHT],screen[320*200];
 struct DM1_Event_V1 source;struct TimelineEvent_Compat event;
 DM1_ViewportPresentReceiptPc34 presentation;
 int physical=-1,ok=0,consumed=0;uint32_t consumedTick=0;
 RT_CHECK(setup(8));
 memset(&dungeon,0,sizeof(dungeon));memset(&things,0,sizeof(things));
 memset(&map,0,sizeof(map));memset(&tiles,0,sizeof(tiles));memset(columns,0,sizeof(columns));
 memset(squares,DUNGEON_ELEMENT_CORRIDOR<<5,sizeof(squares));
 for(int i=0;i<4;i++)heads[i]=THING_NONE;
 dungeon.loaded=dungeon.tilesLoaded=things.loaded=1;dungeon.header.mapCount=1;
 dungeon.maps=&map;dungeon.tiles=&tiles;map.width=3;map.height=1;map.difficulty=1;
 tiles.squareData=squares;tiles.squareCount=3;
 dungeon.columnsCumulativeSquareFirstThingCount=columns;dungeon.dungeonColumnCount=3;
 dungeon.header.squareFirstThingCount=things.squareFirstThingCount=4;things.squareFirstThings=heads;
 world.dungeon=&dungeon;world.things=&things;world.ownsDungeon=0;
 world.party.championCount=1;world.party.activeChampionIndex=0;
 struct ChampionState_Compat* hero=&world.party.champions[0];hero->present=1;
 hero->hp.current=hero->hp.maximum=100;hero->mana.current=hero->mana.maximum=100;
 hero->stamina.current=hero->stamina.maximum=100;hero->food=hero->water=1500;
 for(int i=0;i<CHAMPION_ATTR_COUNT;i++)hero->attributes[i]=50;
 for(int i=0;i<CHAMPION_SLOT_COUNT;i++)hero->inventory[i]=THING_NONE;
 world.magic.magicalLightAmount=12;
 /* Real F0404 publication precedes frontend adoption/presentation. No
  * injected emission, fake current-event flag or renderer cache seed. */
 RT_CHECK(DM1_PC34_C70CreateLightEvent(&world,power,1,&result)&&
  F0735_TIMELINE_NativePeek_Compat(&world.timeline,&physical,&source,&event)&&
  event.fireAtTick==101&&DM1_PC34_C70BindingMatches(&source,&event));
 M11_GameView_Init(&view);view.active=1;view.world=world;view.world.ownsDungeon=0;
 view.sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;strcpy(view.sourceId,"dm1");
 strcpy(view.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e");
#define PALETTE_REQUIRE(c) do{if(!(c)){fprintf(stderr,"C70 palette consumer failure line%d power%d T%u cache%d\n",__LINE__,power,view.world.gameTick,view.dm1ViewportPresentedPaletteIndex);goto done;}}while(0)
 struct DungeonViewLight_Compat light;
 PALETTE_REQUIRE(F0890b_ORCH_ComputeDungeonViewLight_Compat(&view.world,&light));
 int palette=M11_GameView_GetDungeonPaletteIndex(&view);
 PALETTE_REQUIRE(palette>=0&&palette<=5&&palette==light.paletteIndex);
 memset(aperture,7,sizeof(aperture));memset(screen,0,sizeof(screen));memset(&presentation,0,sizeof(presentation));
 PALETTE_REQUIRE(dm1_viewport_3d_present_pc34(aperture,DM1_VIEWPORT_WIDTH,screen,320,200,320,
  1,palette,view.world.party.mapIndex,255,-1,-1,&view.dm1ViewportPresentedPaletteIndex,&presentation)&&
  presentation.valid&&presentation.palette_changed&&presentation.cached_palette_index==palette&&
  presentation.width==DM1_VIEWPORT_WIDTH&&presentation.height==DM1_VIEWPORT_HEIGHT&&
  screen[33*320]==23&&view.dm1ViewportPresentedPaletteIndex==palette);
 struct RngState_Compat rng=view.world.masterRng;
 for(int phase=0;phase<3&&!consumed;phase++) {
  uint32_t before=view.world.gameTick;
  PALETTE_REQUIRE(M11_GameView_AdvanceIdleTick(&view)!=M11_GAME_INPUT_IGNORED&&
   !view.world.pc34NativeTimelineFault&&view.world.gameTick==before+1&&
   view.world.timeline.nowTick==view.world.gameTick&&!memcmp(&rng,&view.world.masterRng,sizeof(rng)));
  int present=F0731_TIMELINE_NativeSlotLookup_Compat(&view.world.timeline,physical,&source,&event);
  consumed=!present||source.type!=70||event.fireAtTick!=101;
  if(consumed)consumedTick=before;
  else PALETTE_REQUIRE(view.world.magic.magicalLightAmount==12&&view.dm1ViewportPresentedPaletteIndex==palette);
 }
 PALETTE_REQUIRE(consumed&&consumedTick==101&&view.dm1ViewportPresentedPaletteIndex==-1&&
  view.world.magic.magicalLightAmount==(power?19:12)&&F0884_ORCH_SourceInputBoundaryReady_Compat(&view.world));
 if(!power)PALETTE_REQUIRE(!view.world.timeline.count);
 else PALETTE_REQUIRE(F0731_TIMELINE_NativeSlotLookup_Compat(&view.world.timeline,physical,&source,&event)&&
  source.type==70&&event.aux0==1&&event.fireAtTick==consumedTick+4&&
  !source.priority&&!source.c_cell&&!source.c_effect&&DM1_PC34_C70BindingMatches(&source,&event));
 ok=1;
done:
 M11_GameView_Shutdown(&view);
#undef PALETTE_REQUIRE
 RT_CHECK(ok);return 1;
}
int main(void)
{
 if(!chain(2,0,7)||!chain(-2,12,-7)||!chain(0,7,0)||!chain(15,0,3)||
  !invalid_and_capacity()||!m11_rune_boundary(0)||!m11_rune_boundary(1)||!preserves_sparse_source_owners()||!m11_paid_light_spell(0,0,1)||!m11_paid_light_spell(1,0,1)||!m11_paid_light_spell(5,0,1)||
  !m11_paid_light_spell(0,0,6)||!m11_paid_light_spell(1,0,6)||!m11_paid_light_spell(5,0,6)||
  !m11_paid_light_spell(5,1,1)||!m11_paid_light_spell(5,2,1)||
  !m11_paid_light_spell(5,3,1)||!m11_paid_light_spell(5,4,1)||!m11_light_pointer(1,0)||!m11_light_pointer(0,0)||!m11_light_pointer(1,1)||!m11_light_pointer(1,2)||
  !m11_palette_expiry_consumer(0)||!m11_palette_expiry_consumer(2))return 1;
 puts("PASS native C70 physical source decay and actual charged LIGHT pointer producer");return 0;
}
