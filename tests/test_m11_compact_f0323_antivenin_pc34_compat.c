/* Regression only: LIFECYCLE_STATUS_POISON already equals canonical75.
 * Actual compact F0322, original raw C14/C25 producers, paid Lo Vi Bro and
 * public inventory/mouth input. No native F0323 or original-media claim. */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "m11_game_view.h"
#include "dm1_pc34_c75_native_timeline.h"
#include "dm1_v1_resident_tp_fixture.h"
static ResidentTpFixture f;
static struct DungeonPotion_Compat potion;
static unsigned char rawPotion[4];
static M11_GameViewState view;
static int click(int x,int y,int button)
{
 int result=M11_GameView_HandlePointerButton(&view,x,y,button);
 (void)M11_GameView_HandlePointerButtonRelease(&view,x,y,button);
 for(int q=0;q<8;q++)(void)M11_GameView_PollDm1SourceCommands(&view);
 return result!=M11_GAME_INPUT_IGNORED;
}
static int inventory(int hero)
{
 int x,y,w,h;if(!M11_GameView_GetV1StatusNameZone(hero,&x,&y,&w,&h))return 0;
 return click(x+w/2,y+h/2,M11_DM1_MOUSE_MASK_RIGHT)&&view.inventoryPanelActive&&view.dm1InventoryChampionOrdinal==hero+1;
}
static int hand(void)
{
 int x,y,w,h;if(!M11_GameView_GetV1InventorySourceSlotBoxZone(9,&x,&y,&w,&h))return 0;
 return click(x+w/2,33+y+h/2,M11_DM1_MOUSE_MASK_LEFT);
}
static int target_poison(const struct TimelineEvent_Compat* event,int hero)
{
 return event->kind==TIMELINE_EVENT_STATUS_TIMEOUT&&event->aux0==DM1_EVENT_POISON_CHAMPION&&
  event->aux2==DM1_EVENT_POISON_CHAMPION&&event->aux4==hero;
}
static int poison_count(int hero)
{
 int count=0;for(int i=0;i<view.world.timeline.count;i++)count+=target_poison(&view.world.timeline.events[i],hero);return count;
}
static int projectile_index(void)
{
 int found=-1;for(int i=0;i<view.world.timeline.count;i++)if(view.world.timeline.events[i].kind==TIMELINE_EVENT_PROJECTILE_MOVE&&
  view.world.timeline.events[i].aux0==0){if(found>=0)return -2;found=i;}return found;
}
static int regression(void)
{
 int ok=0;struct TickResult_Compat producer={0};unsigned short flask=THING_TYPE_POTION<<10;
 RT_CHECK(LIFECYCLE_STATUS_POISON==DM1_EVENT_POISON_CHAMPION&&rt_init(&f,0));
 /* Ordinary constructed source party; all later damage/counter changes below
  * come from actual producers/clock, not a seeded poison or HP receipt. */
 f.world.party.championCount=2;f.world.party.activeChampionIndex=0;
 for(int hero=0;hero<2;hero++) {
  struct ChampionState_Compat* h=&f.world.party.champions[hero];h->present=1;
  h->hp.current=h->hp.maximum=100;h->mana.current=h->mana.maximum=200;
  h->stamina.current=h->stamina.maximum=500;h->food=h->water=1500;h->cell=(uint8_t)hero;
  for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++)h->inventory[slot]=THING_NONE;
  for(int stat=0;stat<CHAMPION_ATTR_COUNT;stat++)h->attributes[stat]=100;
  for(int skill=0;skill<20;skill++)f.world.lifecycle.champions[hero].skills20[skill].experience=10000000;
 }
 memset(&potion,0,sizeof(potion));potion.next=THING_ENDOFLIST;potion.type=12;potion.power=50;
 rawPotion[0]=0xfe;rawPotion[1]=0xff;rawPotion[2]=50;rawPotion[3]=12;
 f.things.potions=&potion;f.things.potionCount=f.things.thingCounts[8]=f.dungeon.header.thingCounts[8]=1;
 f.things.rawThingData[8]=rawPotion;f.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]=flask;
 M11_GameView_Init(&view);view.active=1;view.world=f.world;view.world.ownsDungeon=0;
 view.sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;strcpy(view.sourceId,"dm1");strcpy(view.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e");
#define REQUIRE(c) do{if(!(c)){fprintf(stderr,"compact F0323 regression line%d T%u targetC75%d otherC75%d\n",__LINE__,view.world.gameTick,poison_count(1),poison_count(0));goto done;}}while(0)
 REQUIRE(!F0729_TIMELINE_IsNativePC34_Compat(&view.world.timeline));
 /* Genuine YA-drink C72 is the unrelated status owner we later preserve. */
 REQUIRE(inventory(0)&&hand()&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view)==flask&&click(64,54,M11_DM1_MOUSE_MASK_LEFT)&&
  potion.type==20&&view.world.lifecycle.champions[0].shieldDefense==15&&hand()&&
  view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]==flask);
 int ix,iy,iw,ih;
 REQUIRE(M11_GameView_GetV1StatusNameZone(0,&ix,&iy,&iw,&ih)&&
  click(ix+iw/2,iy+ih/2,M11_DM1_MOUSE_MASK_RIGHT)&&!view.inventoryPanelActive);
 /* Actual paid cure row, not a prefilled type10 or direct consumer helper. */
 REQUIRE(M11_GameView_OpenSpellPanel(&view)&&M11_GameView_EnterRune(&view,0)&&
  M11_GameView_EnterRune(&view,1)&&M11_GameView_EnterRune(&view,4));
 uint32_t packed;int table;struct SpellDefinition_Compat spell;
 REQUIRE(F0750_MAGIC_EncodeRuneSequence_Compat(&view.spellBuffer,&packed)&&F0752_MAGIC_LookupSpellInTable_Compat(packed,&table,&spell)&&
  spell.kind==C1_SPELL_KIND_POTION_COMPAT&&spell.type==10&&M11_GameView_CastSpell(&view)&&potion.type==10&&
  (rawPotion[3]&127)==10&&rawPotion[2]==potion.power);
 uint32_t firstBirth=view.world.gameTick;
 REQUIRE(F0322_ORCH_PoisonChampionWithContext_Compat(&view.world,1,3,&producer,NULL)&&poison_count(1)==1);
 for(int i=0;i<4;i++)REQUIRE(M11_GameView_AdvanceIdleTick(&view)!=M11_GAME_INPUT_IGNORED);
 REQUIRE(F0322_ORCH_PoisonChampionWithContext_Compat(&view.world,1,4,&producer,NULL)&&
  F0322_ORCH_PoisonChampionWithContext_Compat(&view.world,0,2,&producer,NULL)&&poison_count(1)==2&&poison_count(0)==1);
 uint32_t firstDue=firstBirth+36u;
 while(view.world.gameTick<firstDue-1u)REQUIRE(M11_GameView_AdvanceIdleTick(&view)!=M11_GAME_INPUT_IGNORED);
 /* Actual F0212/F0219 raw C14, then actual F0213/C25, at current source
  * time. Its off-party flight T+3 sorts AFTER the first poison T+1, so a
  * successful cancellation really must rebase the raw EventIndex. */
 struct ProjectileCreateInput_Compat input={0};int slot=-1;
 input.category=PROJECTILE_CATEGORY_MAGICAL;input.subtype=PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
 input.ownerKind=PROJECTILE_OWNER_CHAMPION;input.ownerIndex=0;input.mapIndex=1;input.direction=1;input.cell=1;
 input.kineticEnergy=80;input.attack=40;input.stepEnergy=10;input.firstMoveGraceFlag=1;
 input.currentTick=(int)view.world.gameTick;input.associatedThing=0xff83;
 REQUIRE(F0212_ORCH_CreateSourceProjectile_Compat(&view.world,&input,&slot)&&slot==0);
 struct ExplosionCreateInput_Compat explosion={0};explosion.explosionType=C040_EXPLOSION_SMOKE;explosion.attack=100;
 explosion.mapIndex=1;explosion.mapX=explosion.mapY=2;explosion.currentTick=(int)view.world.gameTick;
 explosion.ownerKind=explosion.ownerIndex=explosion.creatorProjectileSlot=-1;
 REQUIRE(F0887_ORCH_CreateSourceExplosion_Compat(&view.world,&explosion,0));
 REQUIRE(inventory(0)&&hand()&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view)==flask&&inventory(1));
 static struct TimelineEvent_Compat retained[TIMELINE_QUEUE_CAPACITY];int count=0,c72=0,c25=0,expectedC14=-1;
 int oldC14=projectile_index();REQUIRE(oldC14>=0);
 for(int i=0;i<view.world.timeline.count;i++) {
  const struct TimelineEvent_Compat* event=&view.world.timeline.events[i];
  if(target_poison(event,1))continue;
  retained[count]=*event;if(event->kind==TIMELINE_EVENT_PROJECTILE_MOVE)expectedC14=count;
  c72+=event->kind==TIMELINE_EVENT_STATUS_TIMEOUT&&event->aux0==DM1_EVENT_CHAMPION_SHIELD;
  c25+=event->kind==TIMELINE_EVENT_EXPLOSION_ADVANCE;count++;
 }
 REQUIRE(c72==1&&c25==1&&expectedC14>=0&&expectedC14<oldC14);
 unsigned char raw14[8],raw15[4],potionBefore[4];memcpy(raw14,f.rawC14,8);memcpy(raw15,f.rawC15,4);memcpy(potionBefore,rawPotion,4);
 struct DungeonProjectile_Compat typed14=f.c14;struct DungeonExplosion_Compat typed15=f.c15;
 struct ProjectileInstance_Compat live14=view.world.projectiles.entries[0];struct ExplosionInstance_Compat live15=view.world.explosions.entries[0];
 int hp[2]={view.world.party.champions[0].hp.current,view.world.party.champions[1].hp.current};
 int otherCount=view.world.lifecycle.champions[0].poisonEventCount;uint32_t tick=view.world.gameTick;struct RngState_Compat rng=view.world.masterRng;
 REQUIRE(click(64,54,M11_DM1_MOUSE_MASK_LEFT)&&potion.type==20&&(rawPotion[3]&127)==20&&rawPotion[2]==potionBefore[2]&&
  DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view)==flask&&view.world.gameTick==tick&&
  !memcmp(&rng,&view.world.masterRng,sizeof(rng))&&view.world.party.champions[0].hp.current==hp[0]&&view.world.party.champions[1].hp.current==hp[1]);
 /* This is expected PASS on the current implementation: the enum75 identity
  * was verified before writing this regression. No artificial RED patch. */
 REQUIRE(poison_count(1)==0&&poison_count(0)==1&&!view.world.lifecycle.champions[1].poisonEventCount&&
  !view.world.party.champions[1].poisonDose&&view.world.lifecycle.champions[0].poisonEventCount==otherCount&&
  view.world.timeline.count==count&&!memcmp(retained,view.world.timeline.events,(size_t)count*sizeof(retained[0])));
 REQUIRE(projectile_index()==expectedC14&&f.c14.eventIndex==expectedC14&&rt_read(f.rawC14+6)==(unsigned)expectedC14&&
  !memcmp(raw14,f.rawC14,6)&&f.c14.next==typed14.next&&f.c14.slot==typed14.slot&&
  f.c14.kineticEnergy==typed14.kineticEnergy&&f.c14.attack==typed14.attack&&
  !memcmp(&live14,&view.world.projectiles.entries[0],sizeof(live14))&&
  !memcmp(raw15,f.rawC15,4)&&!memcmp(&typed15,&f.c15,sizeof(typed15))&&
  !memcmp(&live15,&view.world.explosions.entries[0],sizeof(live15)));
 int sawOtherDamage=0;
 while(view.world.gameTick<firstDue+80u) {
  REQUIRE(M11_GameView_AdvanceIdleTick(&view)!=M11_GAME_INPUT_IGNORED&&poison_count(1)==0&&
   !view.world.lifecycle.champions[1].poisonEventCount&&!view.world.party.champions[1].poisonDose);
  for(int i=0;i<view.lastTickResult.emissionCount;i++) {
   const struct TickEmission_Compat* emission=&view.lastTickResult.emissions[i];
   if(emission->kind==EMIT_CHAMPION_DAMAGED||emission->kind==EMIT_CHAMPION_DAMAGED_SILENT) {
    REQUIRE(emission->payload[0]!=1);if(emission->payload[0]==0)sawOtherDamage=1;
   }
  }
 }
 REQUIRE(sawOtherDamage&&view.world.party.champions[1].hp.current>=hp[1]);ok=1;
done:
 M11_GameView_Shutdown(&view);
#undef REQUIRE
 RT_CHECK(ok);return 1;
}
/* Native cancellation companion: genuine F0322 and F0212 producers, then
 * public inventory/mouth antivenin. The decoded potion is a PRE-INPUT type10
 * fixture; this is not a paid-brewing or original-media claim. */
static int native_antivenin_regression(void)
{
 int ok=0;struct TickResult_Compat producer={0};unsigned short flask=THING_TYPE_POTION<<10;
 RT_CHECK(rt_init(&f,0));
 /* Declare a source world with no C04/NPC before native admission. Keep
  * the real TP and free raw C14 pool; never clear a live native queue. */
 f.tp.next=THING_ENDOFLIST;rt_word(f.rawTp,THING_ENDOFLIST);
 f.things.groupCount=f.things.thingCounts[THING_TYPE_GROUP]=f.dungeon.header.thingCounts[THING_TYPE_GROUP]=0;
 RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
 f.world.party.championCount=2;f.world.party.activeChampionIndex=0;
 for(int hero=0;hero<2;hero++){
  struct ChampionState_Compat *h=&f.world.party.champions[hero];
  F0600_CHAMPION_InitEmpty_Compat(h);h->present=1;h->cell=(unsigned char)hero;
  h->hp.current=h->hp.maximum=100;h->stamina.current=h->stamina.maximum=500;
  h->mana.current=h->mana.maximum=200;h->food=h->water=1500;
  for(int stat=0;stat<CHAMPION_ATTR_COUNT;stat++)h->attributes[stat]=100;
 }
 RT_CHECK(F0859_LIFECYCLE_Init_Compat(&f.world.lifecycle,&f.world.party));
 memset(&potion,0,sizeof(potion));potion.next=THING_ENDOFLIST;potion.type=10;potion.power=50;
 rt_word(rawPotion,THING_ENDOFLIST);rawPotion[2]=50;rawPotion[3]=10;
 f.things.potions=&potion;f.things.potionCount=f.things.thingCounts[8]=f.dungeon.header.thingCounts[8]=1;
 f.things.rawThingData[8]=rawPotion;f.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]=flask;
 RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline,100,8));
 M11_GameView_Init(&view);view.active=1;view.world=f.world;view.world.ownsDungeon=0;
 view.sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;strcpy(view.sourceId,"dm1");
 strcpy(view.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e");
#define NATIVE_CURE(c) do{if(!(c)){fprintf(stderr,"native antivenin line%d T%u fault%d\n",__LINE__,view.world.gameTick,view.world.pc34NativeTimelineFault);goto native_done;}}while(0)
 NATIVE_CURE(F0322_ORCH_PoisonChampionWithContext_Compat(&view.world,1,3,&producer,NULL)&&
  F0322_ORCH_PoisonChampionWithContext_Compat(&view.world,1,4,&producer,NULL)&&
  F0322_ORCH_PoisonChampionWithContext_Compat(&view.world,0,2,&producer,NULL));
 struct ProjectileCreateInput_Compat input={0};int slot=-1;
 input.category=PROJECTILE_CATEGORY_MAGICAL;input.subtype=PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
 input.ownerKind=PROJECTILE_OWNER_CHAMPION;input.ownerIndex=0;input.mapIndex=1;input.direction=1;input.cell=1;
 input.kineticEnergy=80;input.attack=40;input.stepEnergy=10;input.firstMoveGraceFlag=1;
 input.currentTick=(int)view.world.gameTick;input.associatedThing=0xff83;
 NATIVE_CURE(F0212_ORCH_CreateSourceProjectile_Compat(&view.world,&input,&slot)&&slot==0);
 NATIVE_CURE(inventory(0)&&hand()&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view)==flask&&inventory(1));
 struct DM1_Event_V1 beforeSource[8],source;
 struct TimelineEvent_Compat beforePayload[8],payload;
 unsigned char present[8]={0},removeTarget[8]={0},raw14[8];int targetSlot=-1,targetCount=0,projectileSlot=-1;
 for(int i=0;i<8;i++)if(F0731_TIMELINE_NativeSlotLookup_Compat(&view.world.timeline,i,&source,&payload)){
  NATIVE_CURE(source.type!=DM1_EVENT_POISON_CHAMPION||DM1_PC34_C75BindingMatches(&source,&payload));
  beforeSource[i]=source;beforePayload[i]=payload;present[i]=1;
  if(source.type==DM1_EVENT_POISON_CHAMPION&&source.priority==1){targetSlot=i;removeTarget[i]=1;targetCount++;}
  if(payload.kind==TIMELINE_EVENT_PROJECTILE_MOVE&&payload.aux0==0)projectileSlot=i;
 }
 NATIVE_CURE(targetSlot>=0&&targetCount==2&&projectileSlot>targetSlot&&view.world.timeline.count==4&&
  f.c14.eventIndex==projectileSlot&&rt_read(f.rawC14+6)==(unsigned)projectileSlot);
 memcpy(raw14,f.rawC14,8);struct DungeonProjectile_Compat typed14=f.c14;
 struct ProjectileInstance_Compat live14=view.world.projectiles.entries[0];
 uint32_t tick=view.world.gameTick;struct RngState_Compat rng=view.world.masterRng;
 NATIVE_CURE(click(64,54,M11_DM1_MOUSE_MASK_LEFT)&&potion.type==20&&(rawPotion[3]&127)==20&&
  view.world.gameTick==tick&&!memcmp(&rng,&view.world.masterRng,sizeof(rng))&&
  !view.world.pc34NativeTimelineFault&&view.world.timeline.count==2&&
  !view.world.lifecycle.champions[1].poisonEventCount&&!view.world.party.champions[1].poisonDose&&
  view.world.lifecycle.champions[0].poisonEventCount==1&&view.world.party.champions[0].poisonDose==1);
 for(int i=0;i<8;i++){
  int actual=F0731_TIMELINE_NativeSlotLookup_Compat(&view.world.timeline,i,&source,&payload);
  if(removeTarget[i]){NATIVE_CURE(!actual);continue;}
  NATIVE_CURE(actual==present[i]);
  if(!actual)continue;
  NATIVE_CURE(source.map_time==beforeSource[i].map_time&&source.type==beforeSource[i].type&&
   source.priority==beforeSource[i].priority&&source.b_mapX==beforeSource[i].b_mapX&&
   source.b_mapY==beforeSource[i].b_mapY&&source.c_cell==beforeSource[i].c_cell&&
   source.c_effect==beforeSource[i].c_effect&&!memcmp(&beforePayload[i],&payload,sizeof(payload)));
 }
 NATIVE_CURE(!memcmp(raw14,f.rawC14,8)&&!memcmp(&typed14,&f.c14,sizeof(typed14))&&
  !memcmp(&live14,&view.world.projectiles.entries[0],sizeof(live14))&&
  F0729a_TIMELINE_ValidateNativePC34_Compat(&view.world.timeline));
 ok=1;
native_done:
 M11_GameView_Shutdown(&view);
#undef NATIVE_CURE
 RT_CHECK(ok);puts("PASS actual native public antivenin physically cancels C75 and preserves genuine C14 slot");return 1;
}

int main(void)
{
 if(!native_antivenin_regression()||!regression())return 1;
 puts("PASS existing compact F0323 canonical75 paid antivenin cancellation/owners/clock");return 0;
}
