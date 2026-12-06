/* Source-shaped public command regression, not original-media gameplay.
 * Original I34E FIRES F0190 body6158-64d6, repair62f0-6341 executes
 * unsigned (C37-38)==65535 => Type36, but only ATTACK partial death.
 * GROUP.C:852-881. The original opcode proof is ORIGINAL_BRANCH_RESULTS.json.
 */
#define F0231_OWNER_LIBRARY
#include "dm1_native_melee_owner_fixture_pc34.h"
static int pending_c37_case(const char *name,int source,int behavior) {
 struct TickInput_Compat input={0};struct TickResult_Compat result={0};
 struct TimelineEvent_Compat pending,expected,foreign[3];
 unsigned expectedRng=0;int expectedStamina=0,expectedMaxStamina=0,expectedFear=0,expectedDelay=0;
 setup(0);weapons[1].next=THING_NONE;word(rawW+4,THING_NONE);
 w.masterRng.seed=2; /* Existing source instruction-vector seed, not searched. */
 w.party.champions[0].direction=1;
 w.skillAccumulatorPolicy=DM1_SKILL_ACCUMULATOR_UNSIGNED_LATE;
 w.lifecycle.lastCreatureAttackTime=w.gameTick;map.difficulty=1;
 w.party.champions[0].food=w.party.champions[0].water=1500;
 w.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT]=20;
 w.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MINIMUM]=1;
 w.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MAXIMUM]=100;
 g.creatureType=1;rawG[4]=1;map.allowedCreatureTypes[0]=1;
 g.count=1;g.cells=0x04;rawG[5]=g.cells;g.health[1]=1;word(rawG+8,1);
 word(rawG+14,1u<<5);
 REQUIRE(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&w)&&
         F0195_DM1_GROUP_AddAllActiveGroups_Compat(&w)==1,
         "real F0195 source admission produces initial pending C37");
 int found=0;
 for(int e=0;e<w.timeline.count;++e)if(w.timeline.events[e].kind==TIMELINE_EVENT_CREATURE_REACTION&&
    w.timeline.events[e].aux2==DM1_EVENT_UPDATE_BEHAVIOR_GROUP) {
  pending=w.timeline.events[e];++found;
 }
 REQUIRE(found==1&&pending.mapIndex==0&&pending.mapX==2&&pending.mapY==1&&
         pending.fireAtTick==101,"one exact physical source square/deadline C37");
 /* Explicit source-shaped ATTACK/WANDER fixture state. Natural reachability
  * of overlapping ATTACK/C37 is not claimed by this structural test. */
 g.behavior=(unsigned char)behavior;
 word(rawG+14,(rd(rawG+14)&~15u)|(unsigned)behavior);
 w.creatureAI[0].stateKind=behavior==DM1_BEHAVIOR_ATTACK?AI_STATE_ATTACK:AI_STATE_WANDER;
 for(int ordinal=0;ordinal<2;++ordinal) {
  struct TimelineEvent_Compat ev=pending;
  ev.fireAtTick=110;ev.aux2=DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0+ordinal;
  REQUIRE(F0721_TIMELINE_Schedule_Compat(&w.timeline,&ev),"pending C38/C39 repair controls");
 }
 for(int i=0;i<3;++i) {
  foreign[i]=pending;foreign[i].fireAtTick=120+i;
  foreign[i].aux3=0x5a00+i;foreign[i].aux4=0x600+i;
  if(i==0)++foreign[i].mapIndex;
  else if(i==1)++foreign[i].mapX;
  else ++foreign[i].mapY;
  REQUIRE(F0721_TIMELINE_Schedule_Compat(&w.timeline,&foreign[i]),
          "pending C37 mismatched map/x/y controls");
 }
 if(source&&behavior==DM1_BEHAVIOR_ATTACK)
  REQUIRE(expected_tail(0,1,&expectedRng,&expectedStamina,&expectedMaxStamina,
                        &expectedFear,&expectedDelay),"independent source damage/fear/XP/stamina RNG tail");
 input.command=CMD_ATTACK;input.commandArg2=0;
 input.reserved2=CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID|DM1_ACTION_SWING;
 REQUIRE(source?F0888_ORCH_ApplyPlayerInputForSourceMeleePc34_Compat(&w,&input,&result):
                F0888_ORCH_ApplyPlayerInput_Compat(&w,&input,&result),
         "actual public attack takes its existing source or legacy owner");
 REQUIRE(g.count==0&&g.next!=THING_NONE&&g.health[0]==1&&
         rd(rawG+6)==1&&w.creatureAICount==1,"one real partial death retains compacted live/raw owner");
 expected=pending;
 if(source&&behavior==DM1_BEHAVIOR_ATTACK)expected.aux2=DM1_EVENT_UPDATE_ASPECT_CREATURE_3;
 int sourceRecord=0,oldCreature=0,shiftedCreature=0,foreignCount=0;
 for(int e=0;e<w.timeline.count;++e) {
  const struct TimelineEvent_Compat *ev=w.timeline.events+e;
  if(ev->kind!=TIMELINE_EVENT_CREATURE_REACTION)continue;
  for(int i=0;i<3;++i)if(ev->fireAtTick==foreign[i].fireAtTick) {
   REQUIRE(!memcmp(ev,&foreign[i],sizeof(*ev)),
           "mismatched map/x/y C37 keeps its complete payload");
   ++foreignCount;
  }
  if(ev->mapIndex==pending.mapIndex&&ev->mapX==pending.mapX&&ev->mapY==pending.mapY&&
     ev->fireAtTick==pending.fireAtTick&&
     (ev->aux2==DM1_EVENT_UPDATE_BEHAVIOR_GROUP||ev->aux2==DM1_EVENT_UPDATE_ASPECT_CREATURE_3)) {
   fprintf(stderr,"C37CASE %s actualType%d expectedType%d flags%x->%x tick%u RNG%08x\n",
           name,ev->aux2,expected.aux2,pending.aux4,ev->aux4,w.gameTick,w.masterRng.seed);
   REQUIRE(!memcmp(ev,&expected,sizeof(expected)),
           "original C37 record changes only source Type; coordinates, clock, ticks and flags survive");
   ++sourceRecord;
  }
  if(ev->fireAtTick==110&&ev->aux2==DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0)++shiftedCreature;
  if(ev->fireAtTick==110&&ev->aux2==DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1)++oldCreature;
 }
 REQUIRE(foreignCount==3,"all mismatched source-map/location controls survive");
 REQUIRE(sourceRecord==1,"exactly one original pending group event lifetime survives repair");
 REQUIRE(shiftedCreature==1&&oldCreature==(behavior==DM1_BEHAVIOR_ATTACK?0:1),
         "ATTACK deletes killed C38 and shifts C39; WANDER leaves per-creature control records");
 if(source&&behavior==DM1_BEHAVIOR_ATTACK)
  REQUIRE(w.masterRng.seed==expectedRng&&w.party.champions[0].stamina.current==expectedStamina&&
          w.party.champions[0].stamina.maximum==expectedMaxStamina,
          "event anomaly preserves independent source RNG, XP and paid stamina tail");
 printf("PASS public pending C37 partial death %s\n",name);
 return 1;
}
int main(void) {
 int ok=pending_c37_case("I34E-ATTACK",1,DM1_BEHAVIOR_ATTACK);
 ok&=pending_c37_case("I34E-WANDER-control",1,DM1_BEHAVIOR_WANDER);
 ok&=pending_c37_case("legacy-ATTACK-control",0,DM1_BEHAVIOR_ATTACK);
 return !ok;
}
