/* Source-shaped fixture; attack receipts must describe the live target even
 * when F0231 misses and F0190 has no damage plan. No original-media claim. */
#define F0231_OWNER_LIBRARY
#include "dm1_native_melee_owner_fixture_pc34.h"
static int receipt_attack(const char *name,int dexterity,int health,unsigned seed,int miss) {
 struct TickInput_Compat input={0};struct TickResult_Compat result={0};
 setup(0);weapons[1].next=THING_NONE;word(rawW+4,THING_NONE);
 g.health[0]=(unsigned short)health;word(rawG+6,(unsigned)health);
 w.party.champions[0].direction=1;w.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY]=(unsigned char)dexterity;
 w.skillAccumulatorPolicy=DM1_SKILL_ACCUMULATOR_UNSIGNED_LATE;
 w.lifecycle.lastCreatureAttackTime=w.gameTick;map.difficulty=1;
 w.party.champions[0].food=w.party.champions[0].water=1500;
 w.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT]=20;
 w.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MINIMUM]=1;
 w.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MAXIMUM]=100;
 REQUIRE(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&w)&&F0195_DM1_GROUP_AddAllActiveGroups_Compat(&w)==1,"actual raw/typed active owner");
 /* Fixture seed is an existing instruction-vector input, not a searched
  * success seed or a write during a natural game. */
 w.masterRng.seed=seed;
 input.command=CMD_ATTACK;input.commandArg2=0;
 input.reserved2=CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID|DM1_ACTION_SWING;
 uint64_t cursor=w.dm1RuntimeEventSequence;int before=g.health[0];
 REQUIRE(F0888_ORCH_ApplyPlayerInputForSourceMeleePc34_Compat(&w,&input,&result),"actual source attack");
 DM1RuntimeEventReceipt_Compat events[DM1_RUNTIME_EVENT_RECEIPT_CAPACITY];uint64_t dropped=0;int attacks=0;
 size_t n=DM1_RuntimeEventReceiptsSince_Compat(&w,&cursor,events,DM1_RUNTIME_EVENT_RECEIPT_CAPACITY,&dropped);
 REQUIRE(!dropped&&g.next!=THING_NONE&&g.health[0]==rd(rawG+6),"live raw/typed target and complete journal");
 for(size_t i=0;i<n;++i)if(events[i].kind==DM1_RUNTIME_EVENT_PLAYER_ATTACK){
  const DM1RuntimeEventReceipt_Compat *e=events+i;++attacks;
  fprintf(stderr,"%s damage%d outcome%d physicalHP%d->%u receiptHP%d->%d RNG%08x\n",name,e->damage,e->outcome,before,g.health[0],e->hpBefore,e->hpAfter,w.masterRng.seed);
  REQUIRE(e->championIndex==0&&e->groupIndex==0&&e->creatureIndex==0&&e->gameTick==100,"exact source actor/target/clock");
  REQUIRE(e->hpBefore==before&&e->hpAfter==g.health[0],"receipt health agrees with actual live raw/typed health");
  if(miss)REQUIRE(e->damage==0&&g.health[0]==before&&e->outcome==COMBAT_OUTCOME_MISS,"genuine miss leaves health unchanged");
  else REQUIRE(e->damage>0&&g.health[0]<before,"actual preceding hit creates a real damage plan");
 }
 REQUIRE(attacks==1,"one real attack receipt");
 REQUIRE(w.masterRng.seed==(miss?0xa647a669u:0x005e3458u),"journal fix preserves the existing source RNG stream");
 return 1;
}
int main(void){
 int ok=receipt_attack("hit-before-miss",100,1000,2,0);
 ok&=receipt_attack("miss-after-hit",1,2,1,1);
 ok&=receipt_attack("miss-repeat",1,2,1,1);
 return !ok;
}
