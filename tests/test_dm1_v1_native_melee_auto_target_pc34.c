#define F0231_OWNER_LIBRARY
#include "dm1_native_melee_owner_fixture_pc34.h"
static struct DungeonTextString_Compat texts[65];
static unsigned char rawTexts[65*4];
struct Receipt {unsigned rng,hp,stamina;int damage,events;struct TimelineEvent_Compat reaction;};
static int init_case(const char*name,int prefix,int empty,int cycle) {
 setup(0);
 weapons[1].next=THING_NONE;word(rawW+4,THING_NONE);
 g.health[0]=1000;word(rawG+6,1000);
 w.party.champions[0].direction=1;
 w.skillAccumulatorPolicy=DM1_SKILL_ACCUMULATOR_UNSIGNED_LATE;
 w.lifecycle.lastCreatureAttackTime=w.gameTick;map.difficulty=1;
 w.party.champions[0].food=w.party.champions[0].water=1500;
 w.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT]=20;
 w.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MINIMUM]=1;
 w.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MAXIMUM]=100;
 if(empty){sq[7]&=~DUNGEON_SQUARE_MASK_THING_LIST;sq[8]|=DUNGEON_SQUARE_MASK_THING_LIST;}
 REQUIRE(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&w)&&F0195_DM1_GROUP_AddAllActiveGroups_Compat(&w)==1,"initial genuine physical/raw/typed active owner");
 if(prefix){
  memset(texts,0,sizeof(texts));memset(rawTexts,0,sizeof(rawTexts));
  t.textStrings=texts;t.textStringCount=t.thingCounts[THING_TYPE_TEXTSTRING]=65;
  t.rawThingData[THING_TYPE_TEXTSTRING]=rawTexts;d.header.thingCounts[THING_TYPE_TEXTSTRING]=65;
  for(int i=0;i<65;++i){texts[i].next=i==64?(cycle?(THING_TYPE_TEXTSTRING<<10):(THING_TYPE_SENSOR<<10)):((THING_TYPE_TEXTSTRING<<10)|(i+1));word(rawTexts+4*i,texts[i].next);}
  heads[0]=THING_TYPE_TEXTSTRING<<10;
 }
 return 1;
}
static int attack(const char*name,int prefix,struct Receipt*out) {
 struct TickInput_Compat input={0};struct TickResult_Compat result={0};
 REQUIRE(init_case(name,prefix,0,0),"initial fixture");
 input.command=CMD_ATTACK;input.commandArg2=CMD_ATTACK_TARGET_AUTO_GROUP_PC34;
 input.reserved=0 /* explicit creature ordinal; group selection remains genuinely AUTO */;
 input.reserved2=CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID|DM1_ACTION_SWING;
 unsigned expectedRng;int expectedStamina,expectedMaxStamina,expectedFear,expectedDelay=0;
 REQUIRE(expected_tail(0,0,&expectedRng,&expectedStamina,&expectedMaxStamina,&expectedFear,&expectedDelay),"independent source kernel then XP/stamina RNG clone");
 REQUIRE(F0888_ORCH_ApplyPlayerInputForSourceMeleePc34_Compat(&w,&input,&result),"actual auto CMD_ATTACK accepted");
 int damage=0,events=0;
 damage=1000-g.health[0];
 for(int i=0;i<w.timeline.count;++i)if(w.timeline.events[i].aux2==DM1_EVENT_REACTION_PARTY_IS_ADJACENT){
  const struct TimelineEvent_Compat*e=&w.timeline.events[i];
  REQUIRE(e->mapIndex==0&&e->mapX==2&&e->mapY==1&&e->aux0==0&&e->aux1==g.creatureType&&e->fireAtTick==101,"exact native C31 owner/type/source T+1");
  out->reaction=*e;++events;
 }
 fprintf(stderr,"DIAG %s hp%u raw%u next%04x/%04x rng%08x stamina%d emissions%d C31%d\n",name,g.health[0],rd(rawG+6),g.next,rd(rawG),w.masterRng.seed,w.party.champions[0].stamina.current,result.emissionCount,events);
 REQUIRE(g.health[0]<1000&&g.health[0]>0&&rd(rawG+6)==g.health[0]&&g.next==rd(rawG),"actual nonlethal damage preserves native raw/typed owner");
 REQUIRE(w.masterRng.seed==expectedRng&&w.party.champions[0].stamina.current==expectedStamina&&w.party.champions[0].stamina.maximum==expectedMaxStamina,"independent exact native F0231 then XP/stamina RNG order");
 REQUIRE(events==1&&w.creatureAICount==1&&F0511_DUNGEON_GetSquareFirstThing_Compat(&d,&t,0,2,1)==heads[0],"one source reaction and one actual current native owner");
 out->rng=w.masterRng.seed;out->hp=g.health[0];out->stamina=w.party.champions[0].stamina.current;out->events=events;out->damage=damage;
 fprintf(stderr,"AUTO prefix%d HP%u stamina%u RNG%08x C31%d due%u\n",prefix,out->hp,out->stamina,out->rng,events,out->reaction.fireAtTick);
 return 1;
}
static int reject_case(const char*name,int empty,int cycle,int native) {
 struct TickInput_Compat input={0};struct TickResult_Compat result={0};
 REQUIRE(init_case(name,cycle,empty,cycle),"initial negative fixture");
 REQUIRE(empty?F0511_DUNGEON_GetSquareFirstThing_Compat(&d,&t,0,2,1)==THING_ENDOFLIST:heads[0]==(THING_TYPE_TEXTSTRING<<10),"canonical empty or actual structural cycle");
 if(empty)REQUIRE(F0511_DUNGEON_GetSquareFirstThing_Compat(&d,&t,0,2,2)==(THING_TYPE_SENSOR<<10)&&w.creatureAI[0].groupMapX==2&&w.creatureAI[0].groupMapY==2,"next compact row belongs solely to adjacent different square");
 unsigned rng=w.masterRng.seed,stamina=w.party.champions[0].stamina.current;int events=w.timeline.count;
 input.command=CMD_ATTACK;input.commandArg2=CMD_ATTACK_TARGET_AUTO_GROUP_PC34;input.reserved=0 /* explicit creature ordinal; group selection remains genuinely AUTO */;
 input.reserved2=CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID|DM1_ACTION_SWING;
 if(native)(void)F0888_ORCH_ApplyPlayerInputForSourceMeleePc34_Compat(&w,&input,&result);
 else (void)F0888_ORCH_ApplyPlayerInput_Compat(&w,&input,&result);
 REQUIRE(w.masterRng.seed==rng&&g.health[0]==1000&&rd(rawG+6)==1000&&w.party.champions[0].stamina.current==stamina&&w.timeline.count==events&&result.emissionCount==0,"no false attack, RNG, damage, stamina or timer mutation");
 fprintf(stderr,"PASS %s native%d\n",name,native);return 1;
}
int main(void){
 struct Receipt shortR={0},longR={0};int ok=attack("short",0,&shortR);int longOk=attack("65-text-prefix",1,&longR);ok&=longOk;
 if(ok){if(memcmp(&shortR,&longR,sizeof(shortR))){fprintf(stderr,"FAIL source short/long complete command receipts differ\n");ok=0;}else puts("PASS exact auto source attack/RNG/stamina/C31 through65texts");}
 ok&=reject_case("empty-insertion-neighbor",1,0,0);ok&=reject_case("empty-insertion-neighbor",1,0,1);
 ok&=reject_case("bounded-cycle",0,1,0);ok&=reject_case("bounded-cycle",0,1,1);
 return !ok;
}
