/* Actual public shield menu/HIT regression with a synthetic physical group.
 * Original I34E F0407 HIT enters the common tail, never F0402. */
#define F0231_OWNER_LIBRARY
#include "dm1_native_melee_owner_fixture_pc34.h"
#include "m11_game_view.h"
#include "firestaff/dm1/v1/G0491_pc34_compat.h"
#include "firestaff/dm1/v1/G0494_pc34_compat.h"
#include "firestaff/dm1/v1/G0495_pc34_compat.h"
#define CHECK_HIT(c,label) do {if(!(c)){fprintf(stderr,"FAIL shield HIT: %s\n",label);goto cleanup;}}while(0)
static int routing(void) {
 const char* name="F0407 exact admission";
 static const unsigned char expected[44]={
  0,0,1,0,0,0,1,1,0,1,0,0,0,1,1,1,1,1,1,1,0,0,0,0,1,1,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0};
 for(int action=0;action<44;++action) {
  REQUIRE(dm1_v1_action_is_melee_contact_f0407_pc34(action)==expected[action],
          "only original17 F0407 cases admit melee; BLOCK/HIT and effect families do not");
 }
 DM1_MeleeWeaponProfileInputPc34 input={0};DM1_MeleeWeaponProfilePlanPc34 plan={0};
 input.actionIndex=DM1_ACTION_HIT;
 REQUIRE(dm1_v1_melee_weapon_profile_plan_f0402_f0231_pc34(&input,&plan)&&plan.valid&&
         plan.normalizedActionIndex==DM1_ACTION_HIT&&plan.damageFactor==20&&plan.hitProbability==20,
         "lower-level F0402 still exposes generic HIT factor/probability20");
 return 1;
}
static int public_hit(void) {
 static M11_GameViewState state;
 static struct DungeonArmour_Compat shield;
 static unsigned char rawShield[4];
 struct DungeonGroup_Compat groupBefore;unsigned char rawBefore[16];
 int initialized=0,ok=0;unsigned beforeTick,expectedRng;int staminaCost;
 DM1_ActionXpRoute route;static struct GameWorld_Compat expected;
 setup(0);g.health[0]=1000;word(rawG+6,1000);
 weapons[1].next=THING_NONE;word(rawW+4,THING_NONE);
 w.party.champions[0].direction=1;w.party.champions[0].food=w.party.champions[0].water=1500;
 w.party.champions[0].name[0]='A';w.party.champions[0].name[1]=0;
 w.skillAccumulatorPolicy=DM1_SKILL_ACCUMULATOR_UNSIGNED_LATE;
 w.lifecycle.lastCreatureAttackTime=w.gameTick;
 w.lifecycle.champions[0].skills20[DM1_SKILL_IDX_FIGHT].experience=4000;
 w.lifecycle.champions[0].skills20[DM1_SKILL_IDX_NINJA].experience=4000;
 memset(&shield,0,sizeof(shield));memset(rawShield,0,sizeof(rawShield));
 shield.next=THING_ENDOFLIST;shield.type=28;word(rawShield,shield.next);word(rawShield+2,shield.type);
 t.armours=&shield;t.armourCount=t.thingCounts[THING_TYPE_ARMOUR]=1;
 t.rawThingData[THING_TYPE_ARMOUR]=rawShield;d.header.thingCounts[THING_TYPE_ARMOUR]=1;
 w.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]=THING_TYPE_ARMOUR<<10;
 CHECK_HIT(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&w)&&F0195_DM1_GROUP_AddAllActiveGroups_Compat(&w)==1,
           "real front group admitted and pending C37 scheduled");
 M11_GameView_Init(&state);initialized=1;state.active=1;state.world=w;state.world.ownsDungeon=0;
 strcpy(state.sourceId,"dm1");strcpy(state.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e");
 CHECK_HIT(M11_GameView_SetActingChampion(&state,0),"actual shield menu opens");
 unsigned char actions[3];CHECK_HIT(M11_GameView_GetActingActionIndices(&state,actions),"actual action rows");
 CHECK_HIT(actions[0]==DM1_ACTION_BLOCK&&actions[1]==DM1_ACTION_HIT,"source shield set41 BLOCK/HIT rows");
 groupBefore=g;memcpy(rawBefore,rawG,sizeof(rawBefore));beforeTick=state.world.gameTick;
 expected=state.world;staminaCost=3+F0732_COMBAT_RngRandom_Compat(&expected.masterRng,2);
 CHECK_HIT(dm1_v1_action_xp_route(DM1_ACTION_HIT,&route)&&route.valid&&route.skillIndex==9&&route.experienceGain==10,
           "original HIT G0496/G0497 skill9 and XP10");
 struct LevelUpMarker_Compat marker;
 CHECK_HIT(F0884_WORLD_AwardSkillExperience_Compat(&expected,0,route.skillIndex,10,0,&marker)>=0,
           "detached existing source F0304 tail without damage-XP prelude");
 expectedRng=expected.masterRng.seed;
 CHECK_HIT(M11_GameView_TriggerActionRow(&state,1),"actual HIT row returns performed TRUE");
 CHECK_HIT(!memcmp(&g,&groupBefore,sizeof(g))&&!memcmp(rawG,rawBefore,sizeof(rawBefore)),
           "front physical/raw group receives no melee damage or mutation");
 CHECK_HIT(state.world.masterRng.seed==expectedRng,"only original stamina-bit and common F0304 RNG");
 CHECK_HIT(state.world.party.champions[0].stamina.current==100-staminaCost,"exact common F0325 cost");
 CHECK_HIT(state.world.gameTick==beforeTick+1&&state.actingChampionOrdinal==0,"TRUE consumes exactly one input phase and closes menu");
 CHECK_HIT(state.world.lifecycle.champions[0].skills20[route.skillIndex].experience==expected.lifecycle.champions[0].skills20[route.skillIndex].experience&&
           state.world.lifecycle.champions[0].skills20[route.baseSkillIndex].experience==expected.lifecycle.champions[0].skills20[route.baseSkillIndex].experience,
           "exact common skill/base XP, no damage XP");
 CHECK_HIT(state.world.party.champions[0].actionIndex==12&&state.world.party.champions[0].actionDefense==16&&
           state.actionDisabledTicks[0]==3,"HIT defense16 and full C11 T+4 remain after one phase");
 int c11=0;
 for(int i=0;i<state.world.timeline.count;++i) {
  const struct TimelineEvent_Compat* ev=&state.world.timeline.events[i];
  if(ev->kind==TIMELINE_EVENT_ENABLE_CHAMPION_ACTION) {
   CHECK_HIT(ev->fireAtTick==beforeTick+4&&ev->aux4==0,"source C11 deadline/payload");++c11;
  }
 }
 CHECK_HIT(c11==1,"exactly one common action-enable event");
 for(int i=0;i<state.lastTickResult.emissionCount;++i)
  CHECK_HIT(state.lastTickResult.emissions[i].kind!=EMIT_DAMAGE_DEALT,"no melee damage receipt");
 ok=1;printf("PASS actual shield HIT common tail: no melee, full stamina/XP/C11/defense/TRUE phase\n");
cleanup:
 if(initialized)M11_GameView_Shutdown(&state);
 return ok;
}
int main(void){int a=routing();int b=public_hit();return !(a&&b);}
