/* Constructed PC34 source fixtures: paid C73/C74 spells and actual owned
 * Conduit offered WINDOW row. No native boot or original-pixel claim. */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_pc34_c73_c74_native_timeline.h"
#include "dm1_pc34_c72_native_timeline.h"
#include "dm1_pc34_c11_native_timeline.h"
#include "m11_game_view.h"
#include "dm1_v1_action_xp_graphic560_pc34_compat.h"
#include "dm1_v1_skill_experience_pc34_compat.h"
#include "firestaff/dm1/v1/G0494_pc34_compat.h"
#include "dm1_v1_resident_tp_fixture.h"
static struct GameWorld_Compat world;static struct TickResult_Compat result;
static int setup(int cap,int count,int shield)
{
 memset(&world,0,sizeof(world));RT_CHECK(F0881_WORLD_InitDefault_Compat(&world,123));
 world.gameTick=100;world.party.mapIndex=world.partyMapIndex=0;
 world.magic.event73CountThievesEye=count;world.lifecycle.status.thievesEyeCount=(uint16_t)count;
 world.magic.partyShieldDefense=shield;world.lifecycle.status.partyShieldDefense=(int16_t)shield;
 RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&world.timeline,100,cap));memset(&result,0,sizeof(result));return 1;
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
static int core_current(int type,int b,int old)
{
 struct DM1_Event_V1 source;struct TimelineEvent_Compat payload;int physical;
 static struct GameWorld_Compat clone;static struct TimelineQueue_Compat queue;struct RngState_Compat rng;
 uint32_t hash,hash2;RT_CHECK(setup(16,type==73?old:0,type==74?old:0));heroes(&world,2);
 for(int i=0;i<7;i++)RT_CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&world,0));
 if(type==73)RT_CHECK(DM1_PC34_C73CreateSpell(&world,1));
 else RT_CHECK(DM1_PC34_C74CreateShield(&world,1,&result));
 for(int i=0;i<7;i++)RT_CHECK(F0734_TIMELINE_NativeRemove_Compat(&world.timeline,i,NULL,NULL));
 RT_CHECK(F0735_TIMELINE_NativePeek_Compat(&world.timeline,&physical,&source,&payload)&&physical==7&&7>world.timeline.count);
 /* Admitted constructed-current EVENT metadata, not a NEW stack template.
  * C73's B/P/C are all opaque; C74's B is signed and P/C opaque. */
 source.priority=201;source.c_cell=0xef;source.c_effect=0xbe;
 unsigned bits=(unsigned)b&65535u;source.b_mapX=(uint8_t)bits;source.b_mapY=(uint8_t)(bits>>8);
 payload.aux1=b;payload.aux3=0xbeef;payload.aux4=201;
 RT_CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(&world.timeline,7,&source,&payload,1)&&
  DM1_PC34_C73C74BindingMatches(&source,&payload)&&F0891_ORCH_WorldHash_Compat(&world,&hash));
 clone=world;RT_CHECK(F0891_ORCH_WorldHash_Compat(&clone,&hash2)&&hash==hash2);
 clone.timeline.events[7].aux3^=1;queue=clone.timeline;
 RT_CHECK(!F0891_ORCH_WorldHash_Compat(&clone,&hash2)&&!F0884_ORCH_SourceInputBoundaryReady_Compat(&clone)&&
  F0887_ORCH_DispatchTimelineEvents_Compat(&clone,&result)==-1&&clone.pc34NativeTimelineFault&&!memcmp(&queue,&clone.timeline,sizeof(queue)));
 uint32_t due=payload.fireAtTick;RT_CHECK(at(due+9));rng=world.masterRng;
 int before=type==73?world.magic.event73CountThievesEye:world.magic.partyShieldDefense;
 if(type==74) {
  clone=world;queue=clone.timeline;
  RT_CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&clone,NULL)==-1&&clone.pc34NativeTimelineFault&&!memcmp(&queue,&clone.timeline,sizeof(queue)));
 }
 RT_CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&world,type==73?NULL:&result)==1&&!world.pc34NativeTimelineFault&&
  !world.timeline.count&&!memcmp(&rng,&world.masterRng,sizeof(rng)));
 if(type==73)RT_CHECK(world.magic.event73CountThievesEye==((before+255)&255)&&
  world.lifecycle.status.thievesEyeCount==world.magic.event73CountThievesEye&&!result.emissionCount);
 else {
  int expected;RT_CHECK(DM1_PC34_C72Subtract(before,b,&expected)&&world.magic.partyShieldDefense==expected&&
   world.lifecycle.status.partyShieldDefense==expected&&result.emissionCount==1&&
   result.emissions[0].kind==EMIT_DM1_PC34_C74_STATUS_REDRAW&&result.emissions[0].payload[0]==expected&&
   result.emissions[0].payload[1]==(int32_t)(due+9));
 }
 return 1;
}
static int byte_and_preview(void)
{
 RT_CHECK(setup(4,255,0));heroes(&world,2);
 RT_CHECK(DM1_PC34_C73CreateWindow(&world,5)&&!world.magic.event73CountThievesEye&&!world.lifecycle.status.thievesEyeCount);
 RT_CHECK(at(105)&&F0887_ORCH_DispatchTimelineEvents_Compat(&world,NULL)==1&&world.magic.event73CountThievesEye==255&&
  world.lifecycle.status.thievesEyeCount==255);
 RT_CHECK(setup(2,0,0));heroes(&world,2);RT_CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&world,0));
 static struct GameWorld_Compat copy;copy=world;uint32_t before,after;
 RT_CHECK(F0891_ORCH_WorldHash_Compat(&world,&before)&&!DM1_PC34_C73CanCast(&world,1,0,33)&&
  !DM1_PC34_C74CanCast(&world,1,0,30)&&!DM1_PC34_C73CanWindow(&world,5,0,12)&&
  F0891_ORCH_WorldHash_Compat(&world,&after)&&before==after&&!memcmp(&copy.timeline,&world.timeline,sizeof(copy.timeline)));
 RT_CHECK(setup(2,0,0));heroes(&world,2);RT_CHECK(DM1_PC34_C11_Schedule(&world,0,10));
 copy=world;RT_CHECK(DM1_PC34_C73CanCast(&world,1,0,33)&&DM1_PC34_C74CanCast(&world,1,0,30)&&
  DM1_PC34_C73CanWindow(&world,5,0,12)&&!memcmp(&copy.timeline,&world.timeline,sizeof(copy.timeline)));
 /* Existing C11 WINDOW preview is an explicit combined source boundary,
  * not a claim that F0391 offers an action to a disabled champion. */
 return 1;
}
static int same_time_and_partial(void)
{
 RT_CHECK(setup(8,255,0));heroes(&world,2);
 RT_CHECK(DM1_PC34_C73CreateSpell(&world,1)&&DM1_PC34_C73CreateWindow(&world,16)&&
  world.magic.event73CountThievesEye==1&&world.lifecycle.status.thievesEyeCount==1);
 RT_CHECK(at(116)&&F0887_ORCH_DispatchTimelineEvents_Compat(&world,NULL)==2&&
  world.magic.event73CountThievesEye==255&&world.lifecycle.status.thievesEyeCount==255);
 RT_CHECK(setup(8,0,0));heroes(&world,2);
 RT_CHECK(DM1_PC34_C74CreateShield(&world,1,&result)&&DM1_PC34_C74CreateShield(&world,1,&result)&&
  world.magic.partyShieldDefense==16&&world.lifecycle.status.partyShieldDefense==16);
 RT_CHECK(at(164));static struct GameWorld_Compat clone;static struct TickResult_Compat partial;
 clone=world;memset(&partial,0,sizeof(partial));partial.emissionCount=TICK_EMISSION_CAPACITY-1;
 RT_CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&clone,&partial)==-1&&clone.pc34NativeTimelineFault&&
  clone.timeline.count==1&&clone.magic.partyShieldDefense==8&&clone.lifecycle.status.partyShieldDefense==8&&
  partial.emissions[TICK_EMISSION_CAPACITY-1].kind==EMIT_DM1_PC34_C74_STATUS_REDRAW&&
  partial.emissions[TICK_EMISSION_CAPACITY-1].payload[0]==8);
 struct RngState_Compat rng=world.masterRng;
 RT_CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&world,&result)==2&&!world.pc34NativeTimelineFault&&
  !world.magic.partyShieldDefense&&!world.lifecycle.status.partyShieldDefense&&result.emissionCount==2&&
  result.emissions[0].payload[0]==8&&!result.emissions[1].payload[0]&&
  !memcmp(&rng,&world.masterRng,sizeof(rng)));
 return 1;
}
static int enter_spell(M11_GameViewState* view,int type,int ordinal)
{
 if(!M11_GameView_OpenSpellPanel(view)||!M11_GameView_EnterRune(view,ordinal-1))return 0;
 if(type==73)return M11_GameView_EnterRune(view,2)&&M11_GameView_EnterRune(view,1)&&M11_GameView_EnterRune(view,4);
 return M11_GameView_EnterRune(view,0)&&M11_GameView_EnterRune(view,3);
}
static int paid_spell(int type,int ordinal,int old,int mode)
{
 static M11_GameViewState view;int ok=0;
 RT_CHECK(setup(mode?2:16,type==73?old:0,type==74?old:0));heroes(&world,2);
 if(mode==1)RT_CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&world,0));
 if(mode==2)RT_CHECK(DM1_PC34_C11_Schedule(&world,0,10));
 M11_GameView_Init(&view);view.active=1;view.world=world;view.world.ownsDungeon=0;
 view.sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;strcpy(view.sourceId,"dm1");strcpy(view.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e");
#define UI_REQUIRE(c) do{if(!(c)){fprintf(stderr,"C73/74 paid fail line%d type%d ordinal%d old%d mode%d T%u fault%d\n",__LINE__,type,ordinal,old,mode,view.world.gameTick,view.world.pc34NativeTimelineFault);goto done;}}while(0)
 UI_REQUIRE(enter_spell(&view,type,ordinal));uint32_t packed;int table;struct SpellDefinition_Compat spell;
 UI_REQUIRE(F0750_MAGIC_EncodeRuneSequence_Compat(&view.spellBuffer,&packed)&&F0752_MAGIC_LookupSpellInTable_Compat(packed,&table,&spell)&&
  spell.kind==C3_SPELL_KIND_OTHER_COMPAT&&spell.type==(type==73?2:4));
 struct RngState_Compat rng=view.world.masterRng;int mana=view.world.party.champions[0].mana.current;
 static struct TimelineQueue_Compat queue;queue=view.world.timeline;
 if(mode==1) {
  UI_REQUIRE(!M11_GameView_CastSpell(&view)&&view.world.pc34NativeTimelineFault&&view.world.gameTick==100&&
   view.world.party.champions[0].mana.current==mana&&!memcmp(&rng,&view.world.masterRng,sizeof(rng))&&
   !memcmp(&queue,&view.world.timeline,sizeof(queue))&&
   (type==73?view.world.magic.event73CountThievesEye:view.world.magic.partyShieldDefense)==old);
  ok=1;goto done;
 }
 UI_REQUIRE(M11_GameView_CastSpell(&view)&&!view.world.pc34NativeTimelineFault&&view.world.gameTick==101);
 int power=(ordinal+1)*4,delta=old>50?power>>2:power;
 unsigned delay=type==73?(unsigned)((power>>1)*(power>>1)):(unsigned)(power*power);
 int expected=type==73?(old+1)&255:0;if(type==74)UI_REQUIRE(DM1_PC34_C72Subtract(old,-delta,&expected));
 UI_REQUIRE((type==73?view.world.magic.event73CountThievesEye:view.world.magic.partyShieldDefense)==expected&&
  (type==73?view.world.lifecycle.status.thievesEyeCount:view.world.lifecycle.status.partyShieldDefense)==expected);
 struct DM1_Event_V1 source;struct TimelineEvent_Compat payload;int owners=0,c11=0;
 for(int slot=0;slot<view.world.timeline.capacity;slot++)if(F0731_TIMELINE_NativeSlotLookup_Compat(&view.world.timeline,slot,&source,&payload)) {
  if(source.type==type){UI_REQUIRE(!source.priority&&!source.c_cell&&!source.c_effect&&payload.fireAtTick==100u+delay&&
   payload.aux1==(type==73?0:delta)&&DM1_PC34_C73C74BindingMatches(&source,&payload));owners++;}
  if(source.type==11)c11++;
 }
 UI_REQUIRE(owners==1&&c11==1);
 if(type==74)UI_REQUIRE(view.dm1C74StatusRedraw.sequence==1&&view.dm1C74StatusRedraw.championMask==3&&
  view.dm1C74StatusRedraw.partyShieldDefense==expected&&view.dm1C74StatusRedraw.sourceTick==100);
 for(int i=0;i<8;i++)M11_GameView_TickAnimation(&view);
 UI_REQUIRE((type==73?view.world.magic.event73CountThievesEye:view.world.magic.partyShieldDefense)==expected);
 for(unsigned phase=0;phase<800&&view.world.gameTick<=100u+delay;phase++)
  UI_REQUIRE(M11_GameView_AdvanceIdleTick(&view)!=M11_GAME_INPUT_IGNORED&&!view.world.pc34NativeTimelineFault);
 UI_REQUIRE(view.world.gameTick==101u+delay&&
  (type==73?view.world.magic.event73CountThievesEye:view.world.magic.partyShieldDefense)==old);
 if(type==74)UI_REQUIRE(view.dm1C74StatusRedraw.sequence==2&&view.dm1C74StatusRedraw.championMask==3&&
  view.dm1C74StatusRedraw.partyShieldDefense==old&&view.dm1C74StatusRedraw.sourceTick==100u+delay);
 ok=1;
done:
 M11_GameView_Shutdown(&view);
#undef UI_REQUIRE
 RT_CHECK(ok);return 1;
}
static int actual_window_pointer(int mode)
{
 static M11_GameViewState view;static struct DungeonThings_Compat things;
 static struct DungeonWeapon_Compat weapon;static unsigned char raw[4];int ok=0,x,y,w,h,row=-1;
 RT_CHECK(setup(mode==1?2:16,0,0));heroes(&world,2);
 memset(&things,0,sizeof(things));memset(&weapon,0,sizeof(weapon));
 weapon.next=THING_ENDOFLIST;weapon.type=40;weapon.chargeCount=3;
 raw[0]=0xfe;raw[1]=0xff;raw[2]=40;raw[3]=12;
 things.loaded=1;things.weapons=&weapon;things.weaponCount=things.thingCounts[5]=1;things.rawThingData[5]=raw;
 world.things=&things;world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]=THING_TYPE_WEAPON<<10;
 if(mode==1)RT_CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&world,0));
 M11_GameView_Init(&view);view.active=1;view.world=world;view.world.ownsDungeon=0;
 view.sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;strcpy(view.sourceId,"dm1");strcpy(view.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e");
#define W_REQUIRE(c) do{if(!(c)){fprintf(stderr,"WINDOW pointer fail line%d mode%d T%u fault%d\n",__LINE__,mode,view.world.gameTick,view.world.pc34NativeTimelineFault);goto done;}}while(0)
 W_REQUIRE(M11_GameView_GetV1ActionIconCellZone(0,&x,&y,&w,&h)&&
  M11_GameView_HandlePointerButton(&view,x+w/2,y+h/2,M11_DM1_MOUSE_MASK_LEFT)!=M11_GAME_INPUT_IGNORED);
 (void)M11_GameView_HandlePointerButtonRelease(&view,x+w/2,y+h/2,M11_DM1_MOUSE_MASK_LEFT);
 unsigned char actions[3];W_REQUIRE(M11_GameView_GetActingActionIndices(&view,actions));
 for(int i=0;i<3;i++)if(actions[i]==DM1_ACTION_WINDOW)row=i;
 W_REQUIRE(row==2&&actions[0]==13&&actions[1]==23&&view.world.gameTick==100);
 W_REQUIRE(M11_GameView_GetV1ActionMenuRowZone(row,&x,&y,&w,&h));
 struct RngState_Compat rng=view.world.masterRng;uint32_t staminaSeed=rng.seed*UINT32_C(0xbb40e62d)+11u;
 uint32_t windowSeed=staminaSeed*UINT32_C(0xbb40e62d)+11u;
 int skill=M11_GameView_GetSkillLevel(&view,0,DM1_SKILL_IDX_EARTH),range=skill+8;
 unsigned ticks=((windowSeed>>8)&65535u)%(unsigned)range+5u;
 int stamina=view.world.party.champions[0].stamina.current;
 static struct TimelineQueue_Compat queue;queue=view.world.timeline;unsigned char beforeRaw[4];memcpy(beforeRaw,raw,4);
 if(mode==2)strcpy(view.bootAssetMd5,"00000000000000000000000000000000");
 if(mode==3)weapon.chargeCount=2; /* Typed/raw disagreement after genuine menu admission. */
 int click=M11_GameView_HandlePointerButton(&view,x+w/2,y+h/2,M11_DM1_MOUSE_MASK_LEFT);
 if(mode) {
  W_REQUIRE(click==M11_GAME_INPUT_IGNORED&&view.world.pc34NativeTimelineFault&&view.world.gameTick==100&&
   !view.world.magic.event73CountThievesEye&&!view.world.lifecycle.status.thievesEyeCount&&
   !memcmp(&rng,&view.world.masterRng,sizeof(rng))&&!memcmp(&queue,&view.world.timeline,sizeof(queue))&&
   !memcmp(beforeRaw,raw,4)&&view.world.party.champions[0].stamina.current==stamina);
  ok=1;goto done;
 }
 (void)M11_GameView_HandlePointerButtonRelease(&view,x+w/2,y+h/2,M11_DM1_MOUSE_MASK_LEFT);
 W_REQUIRE(click!=M11_GAME_INPUT_IGNORED&&!view.world.pc34NativeTimelineFault&&view.world.gameTick==101&&
  view.world.masterRng.seed==windowSeed&&weapon.chargeCount==2&&((raw[3]>>2)&15)==2&&
  view.world.magic.event73CountThievesEye==1&&view.world.lifecycle.status.thievesEyeCount==1);
 int base=dm1_v1_graphic560_action_stamina_get_pc34(DM1_ACTION_WINDOW);
 W_REQUIRE(stamina-view.world.party.champions[0].stamina.current==base+(int)((staminaSeed>>8)&1u));
 struct DM1_Event_V1 source;struct TimelineEvent_Compat payload;int owners=0,c11=0;
 for(int slot=0;slot<view.world.timeline.capacity;slot++)if(F0731_TIMELINE_NativeSlotLookup_Compat(&view.world.timeline,slot,&source,&payload)) {
  if(source.type==73){W_REQUIRE(payload.fireAtTick==100u+ticks&&!source.priority&&!source.b_mapX&&!source.b_mapY&&
    !source.c_cell&&!source.c_effect&&DM1_PC34_C73C74BindingMatches(&source,&payload));owners++;}
  if(source.type==11){W_REQUIRE(!source.priority&&payload.fireAtTick==100u+(unsigned)dm1_v1_action_disabled_ticks_f0407_pc34(DM1_ACTION_WINDOW));c11++;}
 }
 W_REQUIRE(owners==1&&c11==1);
 for(unsigned phase=0;phase<80&&view.world.gameTick<=100u+ticks;phase++)
  W_REQUIRE(M11_GameView_AdvanceIdleTick(&view)!=M11_GAME_INPUT_IGNORED&&!view.world.pc34NativeTimelineFault);
 W_REQUIRE(view.world.gameTick==101u+ticks&&!view.world.magic.event73CountThievesEye&&!view.world.lifecycle.status.thievesEyeCount);
 ok=1;
done:
 M11_GameView_Shutdown(&view);
#undef W_REQUIRE
 RT_CHECK(ok);return 1;
}
static int preserves_sparse_source_owners(int type)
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
 f.world.lifecycle.champions[0].shieldDefense=27;
 RT_CHECK(DM1_PC34_C72PublishApplied(&f.world,0,27));
 int c72Slot=-1;struct DM1_Event_V1 c72Source;struct TimelineEvent_Compat c72Payload;
 for(int slot=0;slot<f.world.timeline.capacity;slot++)if(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,slot,&source,&event)&&source.type==72) {
  c72Slot=slot;c72Source=source;c72Payload=event;
 }
 RT_CHECK(c72Slot>=0);
 RT_CHECK(c25Slot>=0&&F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,7,&c14Source,&c14Event)&&
  F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,c25Slot,&c25Source,&c25Event));
 c14Live=f.world.projectiles.entries[0];c25Live=f.world.explosions.entries[c25Event.aux0];
 memcpy(rawC14,f.rawC14,8);memcpy(saved15,raw15,12);rng=f.world.masterRng;
 /* Real combined C73/C74 + F0330 staging must preserve these owners;
  * these borrowed source arrays and real ownership receipts cannot change. */
 static struct TimelineQueue_Compat beforePreview;beforePreview=f.world.timeline;
 unsigned char groupsBefore[32],squaresBefore[18];unsigned short headsBefore[8],columnsBefore[7];
 struct DungeonProjectile_Compat typedC14=f.c14;struct DungeonExplosion_Compat typedC15[3];
 memcpy(groupsBefore,f.rawGroups,32);memcpy(squaresBefore,f.squares,18);
 memcpy(headsBefore,f.heads,sizeof(headsBefore));memcpy(columnsBefore,f.columns,sizeof(columnsBefore));memcpy(typedC15,c15,sizeof(typedC15));
 RT_CHECK(F0891_ORCH_WorldHash_Compat(&f.world,&hash)&&
  (type==73?DM1_PC34_C73CanCast(&f.world,1,0,33):DM1_PC34_C74CanCast(&f.world,1,0,30))&&
  F0891_ORCH_WorldHash_Compat(&f.world,&hash2)&&hash==hash2&&
  !memcmp(&beforePreview,&f.world.timeline,sizeof(beforePreview))&&!memcmp(rawC14,f.rawC14,8)&&
  !memcmp(saved15,raw15,12)&&!memcmp(groupsBefore,f.rawGroups,32)&&!memcmp(squaresBefore,f.squares,18)&&
  !memcmp(headsBefore,f.heads,sizeof(headsBefore))&&!memcmp(columnsBefore,f.columns,sizeof(columnsBefore))&&
  !memcmp(&typedC14,&f.c14,sizeof(typedC14))&&!memcmp(typedC15,c15,sizeof(typedC15))&&
  !memcmp(&consumed,&f.world.pc34ConsumedFluxcages[0],sizeof(consumed))&&
  !memcmp(&rng,&f.world.masterRng,sizeof(rng)));
 memset(&result,0,sizeof(result));
 RT_CHECK(type==73?DM1_PC34_C73CreateSpell(&f.world,1):DM1_PC34_C74CreateShield(&f.world,1,&result));
 unsigned ticks=type==73?16u:64u;f.world.gameTick=200u+ticks;
 RT_CHECK(F0724_TIMELINE_Tick_Compat(&f.world.timeline,ticks));memset(&result,0,sizeof(result));
 RT_CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result)==1&&
  !f.world.pc34NativeTimelineFault&&f.world.lifecycle.champions[0].shieldDefense==27&&
  !f.world.magic.event73CountThievesEye&&!f.world.lifecycle.status.thievesEyeCount&&
  !f.world.magic.partyShieldDefense&&!f.world.lifecycle.status.partyShieldDefense&&
  result.emissionCount==(type==73?0:1)&&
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
 RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,c72Slot,&source,&event)&&
  !memcmp(&source,&c72Source,sizeof(source))&&!memcmp(&event,&c72Payload,sizeof(event)));
 clone=f.world;RT_CHECK(F0891_ORCH_WorldHash_Compat(&f.world,&hash)&&
  F0891_ORCH_WorldHash_Compat(&clone,&hash2)&&hash==hash2);return 1;
}
int main(void)
{
 if(!same_time_and_partial()||!preserves_sparse_source_owners(73)||!preserves_sparse_source_owners(74)||!byte_and_preview()||!core_current(73,0x80ff,0)||!core_current(73,0,255)||
  !core_current(74,-32768,-32768)||!core_current(74,0,0)||!core_current(74,32767,32767)||
  !paid_spell(73,1,0,0)||!paid_spell(73,6,0,0)||!paid_spell(73,1,255,0)||
  !paid_spell(74,1,0,0)||!paid_spell(74,6,50,0)||!paid_spell(74,6,51,0)||!paid_spell(74,1,32767,0)||
  !paid_spell(73,1,0,1)||!paid_spell(74,1,0,1)||!paid_spell(73,1,0,2)||!paid_spell(74,1,0,2)||
  !actual_window_pointer(0)||!actual_window_pointer(1)||!actual_window_pointer(2)||!actual_window_pointer(3))return 1;
 puts("PASS native C73/C74 paid spells and source-owned WINDOW pointer contract");return 0;
}
