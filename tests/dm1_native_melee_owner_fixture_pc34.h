/* Explicit synthetic native owner fixture. Public source attack owns real
 * F0190/drop/sensor/death mutations; no direct sensor or kill substitute. */
#define main prior_floor_fixture_main
#include "test_dm1_v1_f0190_floor_weight_runtime_pc34_compat.c"
#undef main
#include "../src/memory/memory_tick_orchestrator_pc34_compat.c"
#undef CHECK
#define REQUIRE(c,label) do {if(!(c)){fprintf(stderr,"FAIL native owner %s: %s\n",name,label);return 0;}}while(0)
/* The damage kernel has separate independent instruction vectors. Here a
 * detached World copy spells out ORIGINAL apply order, not the command body:
 * kernel -> held drop/fear -> real XP owner -> stamina -> source C31 receipt.
 * It never mutates the fixture's live C04, object chains or RNG. */
static int expected_tail(int held, int originalCount, unsigned* rngFinal,
                         int* staminaFinal, int* maxStaminaFinal, int* fearFinal, int* delayFinal)
{
 static struct GameWorld_Compat expected;
 struct CombatantChampionSnapshot_Compat attacker;
 struct CombatantCreatureSnapshot_Compat creature;
 struct WeaponProfile_Compat profile;
 DM1_WeaponInfo info;
 DM1_MeleeF0231ResolveRuntimeInputPc34 input={0};
 DM1_MeleeF0231ResolveRuntimePlanPc34 resolved;
 struct LevelUpMarker_Compat marker;
 expected=w;
 int skill=DM1_SKILL_IDX_SWING;
 if(!dm1_weapon_info_pc34(weapons[0].type,&info) ||
    !orch_build_cmd_attack_weapon_profile_compat(&info,weapons[0].type,
        DM1_ACTION_SWING,skill,&profile) ||
    !orch_build_cmd_attack_champion_snapshot_compat(&expected,0,&info,
        weapons[0].type,1,skill,1,&attacker) ||
    !F0888_ORCH_GetCreatureSnapshot_Compat(&expected,0,0,2,&creature))return 0;
 input.groupCount=1;
 if(!orch_resolve_cmd_melee_runtime_compat(&expected,1,0,&info,1,
      &attacker,&profile,&creature,&input,&resolved) ||
      resolved.combatResult.damageApplied<1 ||
      (creature.attributes&DM1_ATTR_DROP_FIXED_POSS))return 0;
 int damage=resolved.combatResult.damageApplied;
 *fearFinal=0;
 if(originalCount) {
  struct DM1GroupBehaviorContext_Compat context={0};int delay=0;
  context.creatureInfo.properties=creature.properties;
  if(!dm1_v1_melee_f0190_fear_for_source_pc34(&context,originalCount,
       &expected.masterRng,fearFinal,&delay))return 0;
  *delayFinal=delay;
 } else if(held) {
  /* GROUP.C F0188:728 publishes one actual cell draw per held object. */
  (void)F0732_COMBAT_RngRandom_Compat(&expected.masterRng,4);
 }
 int xp=((damage*((creature.properties>>8)&15))>>4)+3;
 if(F0884_WORLD_AwardSkillExperience_Compat(&expected,0,skill,xp,1,&marker)<0)return 0;
 int cost=4+F0732_COMBAT_RngRandom_Compat(&expected.masterRng,4);
 *rngFinal=expected.masterRng.seed;
 *staminaFinal=100-cost;
 *maxStaminaFinal=expected.party.champions[0].stamina.maximum;
 return 1;
}
static int native_owner_case(const char*name,int retained,int held,int count,int levelup) {
 struct TickInput_Compat input={0};struct TickResult_Compat result={0};
 setup(retained);
 w.masterRng.seed=2; /* Existing authentic-owner fixture seed, not searched. */
 w.party.champions[0].direction=1;
 w.skillAccumulatorPolicy=DM1_SKILL_ACCUMULATOR_UNSIGNED_LATE;
 w.lifecycle.lastCreatureAttackTime=w.gameTick;
 map.difficulty=1;
 w.party.champions[0].food=w.party.champions[0].water=1500;
 w.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT]=20;
 w.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MINIMUM]=1;
 w.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MAXIMUM]=100;
 if(held) {g.slot=(THING_TYPE_WEAPON<<10)|1;word(rawG+2,g.slot);}
 if(!held&&!retained){weapons[1].next=THING_NONE;word(rawW+4,THING_NONE);}
 if(count) {
  g.creatureType=1;rawG[4]=1;map.allowedCreatureTypes[0]=1;g.count=count;
  g.cells=(unsigned char)(count==1?0x04:count==2?0x24:0xe4);rawG[5]=g.cells;
  for(int i=1;i<=count;++i){g.health[i]=1;word(rawG+6+2*i,1);}
  word(rawG+14,count<<5);
 }
 if(levelup) {
  w.lifecycle.champions[0].skills20[DM1_SKILL_IDX_FIGHTER].experience=499;
  w.lifecycle.champions[0].skills20[DM1_SKILL_IDX_SWING].experience=499;
 }
 REQUIRE(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&w),"native sixty-owner table initializes");
 REQUIRE(F0195_DM1_GROUP_AddAllActiveGroups_Compat(&w)==1,"actual compact C04 owner receives authentic active-group and C37 admission");
 if(count) {
  /* Explicit initial fixture state after native active-owner creation. */
  g.behavior=DM1_BEHAVIOR_ATTACK;
  word(rawG+14,(rd(rawG+14)&~15u)|DM1_BEHAVIOR_ATTACK);
  w.creatureAI[0].stateKind=AI_STATE_ATTACK;
  REQUIRE(F0720_TIMELINE_Init_Compat(&w.timeline,w.gameTick),"initial ATTACK fixture timeline");
  for(int i=0;i<=count;++i) {
   struct TimelineEvent_Compat ev={0};ev.kind=TIMELINE_EVENT_CREATURE_REACTION;
   ev.fireAtTick=101;ev.mapX=2;ev.mapY=1;ev.aux0=0;ev.aux1=1;
   ev.aux2=DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0+i;
   REQUIRE(F0721_TIMELINE_Schedule_Compat(&w.timeline,&ev),"real native per-creature C38-C41 initial owners");
  }
 }
 if(strstr(name,"frozen"))w.freezeLifeTicks=4;
 input.command=CMD_ATTACK;input.commandArg2=0;
 input.reserved2=CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID|DM1_ACTION_SWING;
 unsigned hp0=g.health[0],hp1=g.health[1],stamina=w.party.champions[0].stamina.current;
 unsigned expectedRng;int expectedStamina,expectedMaxStamina,expectedFear,expectedDelay=0;
 REQUIRE(expected_tail(held,count,&expectedRng,&expectedStamina,&expectedMaxStamina,&expectedFear,&expectedDelay),"independent source-order tail preconditions");
 REQUIRE(F0888_ORCH_ApplyPlayerInputForSourceMeleePc34_Compat(&w,&input,&result),"source attack handled");
 int level=0,kill=0;for(int e=0;e<result.emissionCount;++e) {
  level+=result.emissions[e].kind==EMIT_LEVEL_UP;
  kill+=result.emissions[e].kind==EMIT_KILL_NOTIFY;
 }
 fprintf(stderr,"NATIVE %s HP%u/%u->%u/%u count%u next%04x rawnext%04x slot%04x rawslot%04x pad%04x AIs%d stamina%u->%u max%u RNG%08x level%d kill%d events%d\n",
  name,hp0,hp1,g.health[0],g.health[1],g.count,g.next,rd(rawG),g.slot,rd(rawG+2),pad.next,w.creatureAICount,
  stamina,w.party.champions[0].stamina.current,w.party.champions[0].stamina.maximum,w.masterRng.seed,level,kill,w.timeline.count);
 REQUIRE(w.masterRng.seed==expectedRng&&w.party.champions[0].stamina.current==expectedStamina&&
         w.party.champions[0].stamina.maximum==expectedMaxStamina,"F0190 drop/fear before XP level-up draws before stamina: exact RNG and vitals");
 if(count) {
  REQUIRE(g.behavior==(expectedFear?DM1_BEHAVIOR_FLEE:DM1_BEHAVIOR_ATTACK),"native fear result preserves actual source group behavior");
  if(expectedFear)REQUIRE(w.creatureAI[0].fearCounter==expectedDelay,"exact original adjusted-fear delay reaches the actual active owner");
  int adjacent=0;
  for(int e=0;e<w.timeline.count;++e) {
   const struct TimelineEvent_Compat* ev=w.timeline.events+e;
   if(ev->aux2==DM1_EVENT_REACTION_PARTY_IS_ADJACENT) {
    REQUIRE(ev->aux0==0&&ev->aux1==1&&ev->mapIndex==0&&ev->mapX==2&&ev->mapY==1&&ev->fireAtTick==101,"C31 retains exact native owner/coordinates/deadline");++adjacent;
   }
  }
  REQUIRE(adjacent==(w.freezeLifeTicks?0:1),"source negative C31 is queued after fear except frozen non-Archenemy request");
 }
 REQUIRE(g.health[0]==rd(rawG+6)&&g.health[1]==rd(rawG+8)&&g.next==rd(rawG)&&g.slot==rd(rawG+2),"raw and decoded damage/links stay congruent");
 if(!count) {
  REQUIRE(g.next==THING_NONE&&g.health[0]==0&&w.creatureAICount==0&&kill==1,"one real death retires physical and active group");
  REQUIRE(pad.next==((retained||held)?((THING_TYPE_WEAPON<<10)|1):THING_ENDOFLIST),"exact remaining object or empty pad owner");
  if(held)REQUIRE(weapons[1].next==THING_ENDOFLIST&&rd(rawW+4)==THING_ENDOFLIST&&g.slot==((THING_TYPE_WEAPON<<10)|1),"real held item transfers to floor; source free C04 retains stale Slot");
 } else REQUIRE(g.next!=THING_NONE&&g.count==count-1&&g.health[0]==1&&w.creatureAICount==1&&kill==1,"real partial death compacts one surviving creature and keeps the native active owner");
 if(levelup)REQUIRE(level==1&&w.party.champions[0].stamina.maximum>100,"damage XP produces actual native level-up");
 return 1;
}

static int source_owner_guards(void) {
 const char*name="invalid-native-owner";
 for(int bad=0;bad<4;++bad) {
  setup(0);
  REQUIRE(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&w)&&F0195_DM1_GROUP_AddAllActiveGroups_Compat(&w)==1,"authentic initial owner");
  if(bad==0)word(rawG,THING_NONE);
  if(bad==1)word(rawG+6,2);
  if(bad==2)word(rawG+14,(rd(rawG+14)&~0x60u)|0x20);
  if(bad==3)rawG[4]=1;
  unsigned rng=w.masterRng.seed;struct TickInput_Compat input={0};struct TickResult_Compat result={0};
  input.command=CMD_ATTACK;input.commandArg2=CMD_ATTACK_TARGET_AUTO_GROUP_PC34;
  input.reserved=CMD_ATTACK_CREATURE_AUTO_PC34;
  input.reserved2=CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID|DM1_ACTION_SWING;
  (void)F0888_ORCH_ApplyPlayerInputForSourceMeleePc34_Compat(&w,&input,&result);
  REQUIRE(w.masterRng.seed==rng&&g.health[0]==1&&w.party.champions[0].stamina.current==100&&result.emissionCount==0,"raw allocated/link/health/count/type drift rejects before F0177 RNG and mutation");
 }
 puts("PASS four native owner guards, no source RNG or mutations");return 1;
}

static int source_reaction_long_chain(void) {
 const char *name="long-floor-reaction";
 static struct DungeonTextString_Compat texts[65];
 static unsigned char rawTexts[65*4];
 struct CombatantCreatureSnapshot_Compat creature={0};
 setup(0);
 REQUIRE(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&w)&&
         F0195_DM1_GROUP_AddAllActiveGroups_Compat(&w)==1,"authentic active source owner");
 REQUIRE(F0890b_ORCH_AdmitF0231ReactionSource_Compat(&w,0,0,2,1),"short chain admits the actual C04 owner");
 memset(texts,0,sizeof(texts));memset(rawTexts,0,sizeof(rawTexts));
 t.textStrings=texts;t.textStringCount=t.thingCounts[THING_TYPE_TEXTSTRING]=65;
 t.rawThingData[THING_TYPE_TEXTSTRING]=rawTexts;
 d.header.thingCounts[THING_TYPE_TEXTSTRING]=65;
 for(int i=0;i<65;++i) {
  texts[i].next=i==64?(THING_TYPE_SENSOR<<10):((THING_TYPE_TEXTSTRING<<10)|(i+1));
  word(rawTexts+4*i,texts[i].next);
 }
 heads[0]=THING_TYPE_TEXTSTRING<<10;
 unsigned rng=w.masterRng.seed;
 REQUIRE(F0890b_ORCH_AdmitF0231ReactionSource_Compat(&w,0,0,2,1),"65 structural texts do not hide the source C04/C31 owner");
 REQUIRE(F0720_TIMELINE_Init_Compat(&w.timeline,w.gameTick),"isolated source reaction queue");
 creature.creatureType=g.creatureType;
 REQUIRE(orch_cmd_attack_schedule_f0231_reaction_compat(&w,0,&creature,1,COMBAT_OUTCOME_HIT_DAMAGE),"actual F0231 reaction bridge schedules C31 behind the long chain");
 REQUIRE(w.timeline.count==1&&w.timeline.events[0].aux0==0&&
         w.timeline.events[0].aux1==g.creatureType&&
         w.timeline.events[0].aux2==DM1_EVENT_REACTION_PARTY_IS_ADJACENT&&
         w.timeline.events[0].fireAtTick==101&&w.timeline.events[0].mapX==2&&
         w.timeline.events[0].mapY==1&&w.masterRng.seed==rng,"exact owner/type/deadline/coordinates without extra source RNG");
 texts[64].next=heads[0];word(rawTexts+64*4,texts[64].next);
 REQUIRE(!F0890b_ORCH_AdmitF0231ReactionSource_Compat(&w,0,0,2,1)&&w.masterRng.seed==rng,"cyclic structural chain rejects within the physical bound without RNG");
 puts("PASS source C31 reaction through 65 structural rows; cycle rejected");return 1;
}

#ifndef F0231_OWNER_LIBRARY
int main(void) {
 int ok=source_owner_guards();
 ok&=source_reaction_long_chain();
 ok&=native_owner_case("empty-death",0,0,0,0);
 ok&=native_owner_case("retained-weight-death",1,0,0,0);
 ok&=native_owner_case("held-object-drop",0,1,0,0);
 ok&=native_owner_case("partial",0,0,1,0);
 ok&=native_owner_case("partial-count2",0,0,2,0);
 ok&=native_owner_case("partial-count3",0,0,3,0);
 ok&=native_owner_case("partial-count2-frozen",0,0,2,0);
 ok&=native_owner_case("levelup",0,0,0,1);
 return !ok;
}
#endif
