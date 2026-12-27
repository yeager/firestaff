/* Public PC34 F0399/F0412 regression, with no observation dependency.
 * Synthetic decoded dungeon/champion inputs; not a natural-resource campaign.
 * CHAMPION.C F0303 gives level10 from equal hidden/base XP128000; F0412
 * gives KE(ordinal+2)*24, F0327 attack90/step2, and F0326 a north cell0 C48.
 * All projectiles/events below are created by production constructors. */
#define main paid_projectile_existing_birth_main
#include "test_dm1_native_projectile_birth_pc34_compat.c"
#undef main
#include "m11_game_view.h"
#include "dm1_pc34_c11_native_timeline.h"
#include "dm1_v1_spell_casting_pc34_compat.h"

static struct DungeonExplosion_Compat c15[3];
static unsigned char raw15[12];
enum { SOURCE_C14_POOL_SIZE = 60 };
static struct DungeonProjectile_Compat fullRows[SOURCE_C14_POOL_SIZE];
static unsigned char fullRaw[SOURCE_C14_POOL_SIZE * 8];
static struct DungeonMapDesc_Compat fullMaps[2];
static struct DungeonMapTiles_Compat fullTiles[2];
static unsigned char secondSquares[4];
static unsigned short fullColumns[4];
static int paid_fixture(int native,int capacity,int fullPool)
{
 CHECK(init_fixture(capacity,3));
 if(!native)CHECK(F0720_TIMELINE_Init_Compat(&f.world.timeline,100)&&
  F0720b_TIMELINE_SetCapacity_Compat(&f.world.timeline,capacity));
 memset(c15,0,sizeof(c15));memset(raw15,255,sizeof(raw15));
 for(int n=0;n<3;n++){c15[n].next=THING_NONE;c15[n].type=127;c15[n].centered=1;c15[n].attack=255;}
 f.things.explosions=c15;f.things.rawThingData[15]=raw15;
 f.things.explosionCount=f.things.thingCounts[15]=f.dungeon.header.thingCounts[15]=3;
 if(fullPool) {
  /* Canonical two-map input BEFORE any constructor: one available SFT head
   * becomes the sole used party-floor head; map1 has no floor objects. */
  fullMaps[0]=fullMaps[1]=f.map;fullTiles[0]=f.tiles;fullTiles[1]=f.tiles;
  memset(secondSquares,DUNGEON_ELEMENT_CORRIDOR<<5,sizeof(secondSquares));
  fullTiles[1].squareData=secondSquares;memset(fullColumns,0,sizeof(fullColumns));
  f.dungeon.maps=fullMaps;f.dungeon.tiles=fullTiles;f.dungeon.header.mapCount=2;
  f.dungeon.dungeonColumnCount=4;f.dungeon.columnsCumulativeSquareFirstThingCount=fullColumns;
  f.dungeon.header.squareFirstThingCount=f.things.squareFirstThingCount=1;
  f.squares[1]|=DUNGEON_SQUARE_MASK_THING_LIST;f.sft[0]=THING_ENDOFLIST;
  fullColumns[0]=0;fullColumns[1]=fullColumns[2]=fullColumns[3]=1;
  f.world.pc34F0165DiscardState.last_discarded_map[14]=1;
  memset(fullRows,0,sizeof(fullRows));memset(fullRaw,255,sizeof(fullRaw));
  for(int n=0;n<SOURCE_C14_POOL_SIZE;n++) {
   fullRows[n].next=fullRows[n].slot=fullRows[n].eventIndex=THING_NONE;
   fullRows[n].kineticEnergy=fullRows[n].attack=255;
  }
  f.things.projectiles=fullRows;f.things.rawThingData[14]=fullRaw;
  f.things.projectileCount=f.things.thingCounts[14]=f.dungeon.header.thingCounts[14]=SOURCE_C14_POOL_SIZE;
 }
 f.map.difficulty=1; /* Declared synthetic map XP multiplier. */
 if(fullPool)fullMaps[0].difficulty=fullMaps[1].difficulty=1;
 f.world.party.championCount=1;f.world.party.mapY=1;
 f.world.party.direction=0;f.world.party.activeChampionIndex=0;
 struct ChampionState_Compat* hero=&f.world.party.champions[0];
 hero->present=1;hero->hp.current=hero->hp.maximum=999;
 hero->mana.current=hero->mana.maximum=200;hero->stamina.current=hero->stamina.maximum=500;
 hero->food=hero->water=1000;hero->cell=0;hero->direction=1;
 for(int i=0;i<CHAMPION_SLOT_COUNT;i++)hero->inventory[i]=THING_NONE;
 for(int i=0;i<CHAMPION_ATTR_COUNT;i++)hero->attributes[i]=100;
 for(int i=0;i<20;i++) {
  f.world.lifecycle.champions[0].skills20[i].experience=128000;
  f.world.lifecycle.champions[0].skills20[i].temporaryExperience=0;
 }
 f.squares[0]=(unsigned char)(DUNGEON_ELEMENT_WALL<<5);
 CHECK(F0888_ORCH_GetChampionF0303SkillLevel_Compat(&f.world,0,DM1_SKILL_FIRE)==10);
 return 0;
}
static void adopt_view(M11_GameViewState* v)
{
 M11_GameView_Init(v);v->active=1;v->world=f.world;v->world.ownsDungeon=0;
 v->sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;strcpy(v->sourceId,"dm1");
 strcpy(v->bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e");
}
/* SYMBOL.C F0399:18-24 / MENU.C G0485/G0486: power + floor(5*m/8)
 * + floor(7*m/8), with Lo m8 / Mon m28: literal totals13 /47. */
static int paid_mana_cost(int ordinal){return ordinal==6?47:13;}
static int paid_runes(M11_GameViewState* v,int ordinal)
{
 int opened=M11_GameView_OpenSpellPanel(v),a=0,b=0,c=0;
 if(opened)a=M11_GameView_EnterRune(v,ordinal-1);
 if(a)b=M11_GameView_EnterRune(v,3);
 if(b)c=M11_GameView_EnterRune(v,3);
 int ok=opened&&a&&b&&c&&v->world.party.champions[0].mana.current==200-paid_mana_cost(ordinal)&&v->world.gameTick==100;
 if(!ok)fprintf(stderr,"RUNE diagnostic ordinal%d returns%d/%d/%d/%d mana%d expected%d T%u runes%d status[%s:%s] inspect[%s:%s]\n",ordinal,opened,a,b,c,v->world.party.champions[0].mana.current,200-paid_mana_cost(ordinal),v->world.gameTick,v->spellBuffer.runeCount,v->lastAction,v->lastOutcome,v->inspectTitle,v->inspectDetail);
 return ok;
}
static int c11_owner_count(const struct GameWorld_Compat* world,int expectedTime)
{
 int n=0;
 for(int i=0;i<(F0729_TIMELINE_IsNativePC34_Compat(&world->timeline)?world->timeline.capacity:world->timeline.count);i++) {
  struct DM1_Event_V1 source;struct TimelineEvent_Compat payload;
  if(F0729_TIMELINE_IsNativePC34_Compat(&world->timeline)) {
   if(!F0731_TIMELINE_NativeSlotLookup_Compat(&world->timeline,i,&source,&payload))continue;
  } else payload=world->timeline.events[i];
  if(payload.kind==TIMELINE_EVENT_ENABLE_CHAMPION_ACTION) {
   if(payload.fireAtTick!=(unsigned)expectedTime||payload.aux4!=0)return -1;
   if(F0729_TIMELINE_IsNativePC34_Compat(&world->timeline)&&
      (source.type!=11||source.priority!=0||source.b_mapX!=0))return -1;
   n++;
  }
 }
 return n;
}
struct PaidCastFacts { uint32_t rng;unsigned long fireExperience; };
static struct PaidCastFacts castFacts[2][2];
static int actual_paid_birth_and_retirement(int native,int ordinal)
{
 static M11_GameViewState view;int ok=0,eventIndex=-1;
 CHECK(!paid_fixture(native,128,0));adopt_view(&view);
#define PAID(c) do{if(!(c)){fprintf(stderr,"FAIL paid native%d power%d line%d T%u fault%d C14%d C15%d queue%d\n",native,ordinal,__LINE__,view.world.gameTick,view.world.pc34NativeTimelineFault,view.world.projectiles.count,view.world.explosions.count,view.world.timeline.count);goto done;}}while(0)
 PAID(paid_runes(&view,ordinal));
 int castReturn=M11_GameView_CastSpell(&view);
 if(!castReturn||view.world.gameTick!=101||view.world.pc34NativeTimelineFault) {
  struct SpellDefinition_Compat definition;uint32_t symbols=0;int lookup=-1;
  int encoded=F0750_MAGIC_EncodeRuneSequence_Compat(&view.spellBuffer,&symbols);
  int found=encoded&&F0752_MAGIC_LookupSpellInTable_Compat(symbols,&lookup,&definition);
  fprintf(stderr,"CAST diagnostic return%d status[%s:%s] inspect[%s:%s] M11Fire%d F0888Fire%d encoded%d symbols%08x found%d table%d base%d skill%d required%d mana%d runes%d\n",
   castReturn,view.lastAction,view.lastOutcome,view.inspectTitle,view.inspectDetail,
   M11_GameView_GetSkillLevel(&view,0,DM1_SKILL_FIRE),F0888_ORCH_GetChampionF0303SkillLevel_Compat(&view.world,0,DM1_SKILL_FIRE),encoded,(unsigned)symbols,found,lookup,
   found?definition.baseRequiredSkillLevel:-1,found?definition.skillIndex:-1,found?definition.baseRequiredSkillLevel+ordinal:-1,
   view.world.party.champions[0].mana.current,view.spellBuffer.runeCount);
  for(int n=0;n<M11_GameView_GetMessageLogCount(&view);n++)fprintf(stderr,"CAST log %s\n",M11_GameView_GetMessageLogEntry(&view,n));
 }
 PAID(castReturn&&view.world.gameTick==101&&!view.world.pc34NativeTimelineFault);
 PAID(view.world.party.champions[0].mana.current==200-paid_mana_cost(ordinal));
 /* The original three paid-control fields precede every later lifecycle
  * oracle: a reported accepted spell must have an actual source birth. */
 PAID(view.world.projectiles.count==1&&view.world.projectiles.entries[0].reserved3);
 const struct ProjectileInstance_Compat* live=&view.world.projectiles.entries[0];
 PAID(live->ownerKind==PROJECTILE_OWNER_CHAMPION&&live->ownerIndex==0&&
  live->reserved1==0xff80&&live->kineticEnergy==(ordinal+2)*24&&live->attack==90&&
  live->stepEnergy==2&&live->firstMoveGraceFlag==1&&live->cell==0&&live->direction==0&&
  live->mapIndex==0&&live->mapX==0&&live->mapY==1&&live->scheduledAtTick==101);
 PAID(view.world.party.champions[0].direction==0&&f.c14[0].slot==0xff80&&
  f.c14[0].kineticEnergy==(ordinal+2)*24&&f.c14[0].attack==90&&
  read_u16(f.rawC14[0]+2)==0xff80&&F0890g_ORCH_ValidateF0218ImpactOwner_Compat(&view.world,0));
 eventIndex=f.c14[0].eventIndex;
 if(native) {
  struct DM1_Event_V1 ev;struct TimelineEvent_Compat payload;
  PAID(F0731_TIMELINE_NativeSlotLookup_Compat(&view.world.timeline,eventIndex,&ev,&payload)&&
   ev.type==48&&ev.priority==0&&ev.map_time==DM1_MAP_TIME_MAKE(0,101)&&
   ev.b_mapX==0&&ev.b_mapY==56&&ev.c_cell==32&&ev.c_effect==32&&payload.aux0==0);
  /* F0326 set4; the real same-input End periodic pass decremented once. */
  PAID(view.world.projectileDisabledMovementTicks==3&&view.world.lastProjectileDisabledMovementDirection==0);
 }
 PAID(view.dm1V1MovementPipeline.projectileDisabledMovementTicks==3&&
  view.dm1V1MovementPipeline.lastProjectileDisabledMovementDirection==0);
 PAID(c11_owner_count(&view.world,142)==1);
 PAID(view.world.lifecycle.champions[0].skills20[DM1_SKILL_FIRE].experience>128000);
 castFacts[native][ordinal==6].rng=view.world.masterRng.seed;
 castFacts[native][ordinal==6].fireExperience=view.world.lifecycle.champions[0].skills20[DM1_SKILL_FIRE].experience;
 for(int i=0;i<8&&view.world.projectiles.count;i++)
  PAID(M11_GameView_AdvanceIdleTick(&view)!=M11_GAME_INPUT_IGNORED&&!view.world.pc34NativeTimelineFault);
 PAID(!view.world.projectiles.count&&f.c14[0].next==THING_NONE&&read_u16(f.rawC14[0])==THING_NONE&&
  view.world.projectiles.entries[0].slotIndex==-1&&!view.world.projectiles.entries[0].reserved3);
 if(native)PAID(f.c14[0].eventIndex==eventIndex);
 for(int i=0;i<48&&view.world.gameTick<=143;i++)
  PAID(M11_GameView_AdvanceIdleTick(&view)!=M11_GAME_INPUT_IGNORED&&!view.world.pc34NativeTimelineFault);
 PAID(view.world.gameTick>=143&&!view.world.explosions.count&&c15[0].next==THING_NONE&&
  read_u16(raw15)==THING_NONE&&c11_owner_count(&view.world,142)==0);
 ok=1;
done:
 M11_GameView_Shutdown(&view);
#undef PAID
 CHECK(ok);printf("PASS paid %s power%d C14/C48/params/C11/retirement\n",native?"native":"compact",ordinal);return 0;
}
static int actual_full_pool_no_birth(int native)
{
 static M11_GameViewState view;static struct ProjectileList_Compat oldLive;
 static struct DungeonProjectile_Compat oldRows[SOURCE_C14_POOL_SIZE];
 static unsigned char oldRaw[SOURCE_C14_POOL_SIZE*8];
 int ok=0,slot;
 CHECK(!paid_fixture(native,128,1));adopt_view(&view);
#define FULL(c) do{if(!(c)){fprintf(stderr,"FAIL fullpool native%d line%d T%u fault%d count%d\n",native,__LINE__,view.world.gameTick,view.world.pc34NativeTimelineFault,view.world.projectiles.count);goto done;}}while(0)
 for(int i=0;i<SOURCE_C14_POOL_SIZE;i++) {
  struct ProjectileCreateInput_Compat input;make_launch(&input,1,0);
  input.mapY=1;input.ownerKind=PROJECTILE_OWNER_CHAMPION;input.ownerIndex=0;
  FULL(F0212_ORCH_CreateSourceProjectile_Compat(&view.world,&input,&slot)&&slot==i);
 }
 FULL(view.world.pc34F0165DiscardState.last_discarded_map[14]==1);
 oldLive=view.world.projectiles;memcpy(oldRows,fullRows,sizeof(oldRows));memcpy(oldRaw,fullRaw,sizeof(oldRaw));
 FULL(paid_runes(&view,1)&&M11_GameView_CastSpell(&view)&&view.world.gameTick==101&&!view.world.pc34NativeTimelineFault);
 FULL(view.world.pc34F0165DiscardState.last_discarded_map[14]==0);
 FULL(view.dm1V1MovementPipeline.projectileDisabledMovementTicks==3&&
  view.dm1V1MovementPipeline.lastProjectileDisabledMovementDirection==0);
 FULL(view.world.projectiles.count==SOURCE_C14_POOL_SIZE&&
  !memcmp(&oldLive,&view.world.projectiles,sizeof(oldLive))&&
  !memcmp(oldRows,fullRows,sizeof(oldRows))&&!memcmp(oldRaw,fullRaw,sizeof(oldRaw)));
 FULL(view.world.party.champions[0].mana.current==187&&view.world.party.champions[0].direction==0&&
  view.world.lifecycle.champions[0].skills20[DM1_SKILL_FIRE].experience>128000&&
  c11_owner_count(&view.world,142)==1&&view.world.projectileDisabledMovementTicks==3&&
  view.world.lastProjectileDisabledMovementDirection==0);
 ok=1;
done:
 M11_GameView_Shutdown(&view);
#undef FULL
 CHECK(ok);return 0;
}
static int actual_joint_capacity_reject(void)
{
 static M11_GameViewState view;static struct GameWorld_Compat before,after;
 static unsigned char rawBefore[sizeof(f.rawC14)],raw15Before[sizeof(raw15)],squaresBefore[4];
 static struct DungeonProjectile_Compat typedBefore[3];
 static struct DungeonExplosion_Compat c15Before[3];
 static unsigned short headsBefore[4],columnsBefore[2];int ok=0;
 CHECK(!paid_fixture(1,1,0));adopt_view(&view);
#define REJECT(c) do{if(!(c)){fprintf(stderr,"FAIL jointreject line%d\n",__LINE__);goto done;}}while(0)
 REJECT(paid_runes(&view,1));before=view.world;memcpy(rawBefore,f.rawC14,sizeof(rawBefore));
 memcpy(typedBefore,f.c14,sizeof(typedBefore));memcpy(c15Before,c15,sizeof(c15Before));
 memcpy(raw15Before,raw15,sizeof(raw15Before));memcpy(squaresBefore,f.squares,sizeof(squaresBefore));
 memcpy(headsBefore,f.sft,sizeof(headsBefore));memcpy(columnsBefore,f.columns,sizeof(columnsBefore));
 REJECT(!M11_GameView_CastSpell(&view)&&view.world.pc34NativeTimelineFault==1);
 after=view.world;after.pc34NativeTimelineFault=before.pc34NativeTimelineFault;
 REJECT(!memcmp(&before,&after,sizeof(before))&&!memcmp(rawBefore,f.rawC14,sizeof(rawBefore))&&
  !memcmp(typedBefore,f.c14,sizeof(typedBefore))&&!memcmp(c15Before,c15,sizeof(c15Before))&&
  !memcmp(raw15Before,raw15,sizeof(raw15Before))&&!memcmp(squaresBefore,f.squares,sizeof(squaresBefore))&&
  !memcmp(headsBefore,f.sft,sizeof(headsBefore))&&!memcmp(columnsBefore,f.columns,sizeof(columnsBefore)));
 ok=1;
done:
 M11_GameView_Shutdown(&view);
#undef REJECT
 CHECK(ok);return 0;
}
static int actual_existing_c11_one_free(void)
{
 static M11_GameViewState view;int ok=0;
 CHECK(!paid_fixture(1,2,0));adopt_view(&view);
#define OLD(c) do{if(!(c)){fprintf(stderr,"FAIL existing C11 line%d fault%d\n",__LINE__,view.world.pc34NativeTimelineFault);goto done;}}while(0)
 OLD(DM1_PC34_C11_Schedule(&view.world,0,40));
 OLD(paid_runes(&view,1)&&M11_GameView_CastSpell(&view)&&!view.world.pc34NativeTimelineFault);
 OLD(view.world.timeline.count==2&&view.world.projectiles.count==1&&f.c14[0].eventIndex==1&&
  F0890g_ORCH_ValidateF0218ImpactOwner_Compat(&view.world,0)&&c11_owner_count(&view.world,162)==1);
 {struct DM1_Event_V1 source;struct TimelineEvent_Compat payload;
  OLD(F0731_TIMELINE_NativeSlotLookup_Compat(&view.world.timeline,0,&source,&payload)&&source.type==11&&
   source.map_time==DM1_MAP_TIME_MAKE(0,162));}
 ok=1;
done:
 M11_GameView_Shutdown(&view);
#undef OLD
 CHECK(ok);return 0;
}
static int unknown_compact_keeps_legacy_gate(void)
{
 static M11_GameViewState view;int ok=0;
 CHECK(!paid_fixture(0,128,0));adopt_view(&view);
 strcpy(view.bootAssetMd5,"00000000000000000000000000000000");
 view.world.projectileDisabledMovementTicks=7;
 view.world.lastProjectileDisabledMovementDirection=2;
 view.dm1V1MovementPipeline.projectileDisabledMovementTicks=2;
 view.dm1V1MovementPipeline.lastProjectileDisabledMovementDirection=1;
#define UNKNOWN(c) do{if(!(c)){fprintf(stderr,"FAIL unknown compact line%d\n",__LINE__);goto done;}}while(0)
 UNKNOWN(paid_runes(&view,1)&&M11_GameView_CastSpell(&view)&&view.world.projectiles.count==1);
 UNKNOWN(view.world.projectileDisabledMovementTicks==6&&view.world.lastProjectileDisabledMovementDirection==2);
 UNKNOWN(view.dm1V1MovementPipeline.projectileDisabledMovementTicks==1&&
  view.dm1V1MovementPipeline.lastProjectileDisabledMovementDirection==1);
 ok=1;
done:
 M11_GameView_Shutdown(&view);
#undef UNKNOWN
 CHECK(ok);return 0;
}
/* MENU.C F0412:1868: Lo/Water2 gives3*(4+2*2)=24. CHAMPION.C
 * F0327:2099-2102: MaxMana15 gives step9;24<36 gives KE27/step8.
 * SYMBOL.C F0399 / G0485: Lo Des Ven costs1+6+4=11. This checks only
 * actual birth: native C75 poison aftermath is a separate open family. */
static int actual_paid_weak_poison_birth(int native)
{
 static M11_GameViewState view;int ok=0;
 CHECK(!paid_fixture(native,128,0));
 for(int i=0;i<20;i++)f.world.lifecycle.champions[0].skills20[i].experience=500;
 f.world.party.champions[0].mana.current=f.world.party.champions[0].mana.maximum=15;
 CHECK(F0888_ORCH_GetChampionF0303SkillLevel_Compat(&f.world,0,DM1_SKILL_WATER)==2);
 adopt_view(&view);
#define POISON(c) do{if(!(c)){fprintf(stderr,"FAIL weak poison native%d line%d T%u fault%d C14%d\n",native,__LINE__,view.world.gameTick,view.world.pc34NativeTimelineFault,view.world.projectiles.count);goto done;}}while(0)
 POISON(M11_GameView_GetSkillLevel(&view,0,DM1_SKILL_WATER)==2);
 POISON(M11_GameView_OpenSpellPanel(&view)&&M11_GameView_EnterRune(&view,0)&&
  M11_GameView_EnterRune(&view,4)&&M11_GameView_EnterRune(&view,0));
 POISON(view.world.party.champions[0].mana.current==4&&view.world.gameTick==100);
 POISON(M11_GameView_CastSpell(&view)&&view.world.gameTick==101&&!view.world.pc34NativeTimelineFault);
 POISON(view.world.party.champions[0].mana.current==4&&view.world.projectiles.count==1);
 const struct ProjectileInstance_Compat* live=&view.world.projectiles.entries[0];
 POISON(live->reserved3&&live->slotIndex==0&&live->reserved1==0xff86&&
  live->kineticEnergy==27&&live->attack==90&&live->poisonAttack==27&&
  live->stepEnergy==8&&live->firstMoveGraceFlag==1&&live->scheduledAtTick==101&&
  live->mapIndex==0&&live->mapX==0&&live->mapY==1&&live->cell==0&&live->direction==0);
 POISON(f.c14[0].slot==0xff86&&f.c14[0].kineticEnergy==27&&f.c14[0].attack==90&&
  read_u16(f.rawC14[0]+2)==0xff86&&f.rawC14[0][4]==27&&f.rawC14[0][5]==90&&
  F0890g_ORCH_ValidateF0218ImpactOwner_Compat(&view.world,0));
 POISON(c11_owner_count(&view.world,116)==1);
 if(native) {
  struct DM1_Event_V1 event;struct TimelineEvent_Compat payload;
  POISON(F0731_TIMELINE_NativeSlotLookup_Compat(&view.world.timeline,f.c14[0].eventIndex,&event,&payload)&&
   event.type==48&&event.priority==0&&event.map_time==DM1_MAP_TIME_MAKE(0,101)&&
   event.b_mapX==0&&event.b_mapY==56&&event.c_cell==32&&event.c_effect==128&&
   payload.kind==TIMELINE_EVENT_PROJECTILE_MOVE&&payload.aux0==0);
 }else {
  int q=f.c14[0].eventIndex;
  POISON(q<view.world.timeline.count&&view.world.timeline.events[q].kind==TIMELINE_EVENT_PROJECTILE_MOVE&&
   view.world.timeline.events[q].aux0==0&&view.world.timeline.events[q].aux2==48);
 }
 ok=1;
done:
 M11_GameView_Shutdown(&view);
#undef POISON
 CHECK(ok);printf("PASS paid weak Poison Bolt %s KE27/poison27/step8/C48/C11\n",native?"native":"compact");return 0;
}

/* Inclusion harnesses may name only this paid-test entry. Keep the inner
 * projectile-birth rename independent and standalone builds as main. */
#ifndef DM1_M11_PAID_PROJECTILE_TEST_ENTRY
#define DM1_M11_PAID_PROJECTILE_TEST_ENTRY main
#endif
int DM1_M11_PAID_PROJECTILE_TEST_ENTRY(void)
{
 CHECK(!actual_paid_birth_and_retirement(0,1));CHECK(!actual_paid_birth_and_retirement(0,6));
 CHECK(!actual_paid_birth_and_retirement(1,1));CHECK(!actual_paid_birth_and_retirement(1,6));
 for(int p=0;p<2;p++)CHECK(castFacts[0][p].rng==castFacts[1][p].rng&&
  castFacts[0][p].fireExperience==castFacts[1][p].fireExperience);
 CHECK(!actual_full_pool_no_birth(0));CHECK(!actual_full_pool_no_birth(1));
 CHECK(!actual_joint_capacity_reject());
 CHECK(!actual_existing_c11_one_free());CHECK(!unknown_compact_keeps_legacy_gate());
 CHECK(!actual_paid_weak_poison_birth(0));CHECK(!actual_paid_weak_poison_birth(1));
 puts("PASS public paid projectile source production and joint native admission");return 0;
}
