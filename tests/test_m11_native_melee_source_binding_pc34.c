#define F0231_OWNER_LIBRARY
#include "dm1_native_melee_owner_fixture_pc34.h"
#include "m11_game_view.h"
#include "firestaff/dm1/v1/G0492_pc34_compat.h"
/* Local cleanup gate leaves the included fixture functions' REQUIRE unchanged. */
#define PUBLIC_REQUIRE(c,label) do {if(!(c)){fprintf(stderr,"FAIL native owner %s: %s\n",name,label);goto cleanup;}}while(0)
static int public_case(const char* name,const char* md5,int native,int weaponSubtype) {
 static M11_GameViewState state;
 int initialized=0,ok=0;
 setup(0);
 g.health[0]=1000;word(rawG+6,1000);
 weapons[1].next=THING_NONE;word(rawW+4,THING_NONE);
 weapons[0].type=weaponSubtype;word(rawW+2,weaponSubtype);
 w.party.champions[0].direction=1;
 w.party.champions[0].name[0]='A';w.party.champions[0].name[1]='\0';
 w.party.champions[0].food=w.party.champions[0].water=1500;
 w.skillAccumulatorPolicy=DM1_SKILL_ACCUMULATOR_UNSIGNED_LATE;
 w.lifecycle.lastCreatureAttackTime=100;
 PUBLIC_REQUIRE(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&w),"native active owner table");
 PUBLIC_REQUIRE(F0195_DM1_GROUP_AddAllActiveGroups_Compat(&w)==1,"native physical C04 receives C37");
 M11_GameView_Init(&state);initialized=1;state.active=1;state.world=w;
 state.world.ownsDungeon=0; /* The included fixture owns these static buffers. */
 /* Explicit synthetic startup fixture, matching native admitted program
  * metadata. Real media is not installed or copied to this source-only test. */
 strcpy(state.sourceId,"dm1");strcpy(state.bootAssetMd5,md5);
 PUBLIC_REQUIRE(M11_GameView_SetActingChampion(&state,0),"actual action menu opens");
 unsigned char actions[3];PUBLIC_REQUIRE(M11_GameView_GetActingActionIndices(&state,actions),"actual exposed native action rows");
 int row=-1;for(int i=0;i<3;++i)if(actions[i]!=DM1_ACTION_BLOCK&&dm1_v1_graphic560_action_damage_factor_get_pc34(actions[i])>0){row=i;break;}
 PUBLIC_REQUIRE(row>=0,"a genuine exposed melee row exists");
 unsigned before=state.world.gameTick;int initialHP=g.health[0];
 /* Clone the explicit source F0407 cost sample, then predict the command's
  * damage through the independently vector-tested kernel. Legacy uses its
  * own unchanged eager snapshot/resolver. Neither clone writes live state. */
 static struct GameWorld_Compat expected;expected=state.world;
 (void)F0732_COMBAT_RngRandom_Compat(&expected.masterRng,2);
 /* GROUP.C F0177 calls F0229 even for a centered single creature;
  * F0228's actual direction-order sample belongs before F0231. */
 PUBLIC_REQUIRE(orch_cmd_attack_f0177_creature_slot_compat(&expected,0,0,2,1)==0,
         "real native auto-target ordinal and its source RNG prefix");
 DM1_ActionXpRoute route;DM1_WeaponInfo weapon;
 struct CombatantChampionSnapshot_Compat attacker;
 struct CombatantCreatureSnapshot_Compat defender;
 struct WeaponProfile_Compat profile;
 DM1_MeleeF0231ResolveRuntimeInputPc34 input={0};
 DM1_MeleeF0231ResolveRuntimePlanPc34 resolved;
 PUBLIC_REQUIRE(dm1_v1_action_xp_route(actions[row],&route)&&dm1_weapon_info_pc34(weapons[0].type,&weapon),"actual action/weapon source metadata");
 PUBLIC_REQUIRE(orch_build_cmd_attack_champion_snapshot_compat(&expected,0,&weapon,weapons[0].type,1,route.skillIndex,native,&attacker)&&
    F0888_ORCH_GetCreatureSnapshot_Compat(&expected,0,0,0,&defender)&&
    orch_build_cmd_attack_weapon_profile_compat(&weapon,weapons[0].type,actions[row],route.skillIndex,&profile),"detached exact command snapshot");
 input.groupCount=1;
 PUBLIC_REQUIRE(orch_resolve_cmd_melee_runtime_compat(&expected,native,0,&weapon,1,&attacker,&profile,&defender,&input,&resolved),"detached damage prediction");
 int predicted=resolved.combatResult.damageApplied;
 /* No kill/fear/drop in this fixture. Actual F0304 is copied, then the
  * one F0231 stamina draw. Command F0407 XP stays below next level, and
  * T100 End has only future C31/C37/C11 and no regeneration RNG. */
 struct LevelUpMarker_Compat marker;
 if(predicted) {
  int xp=((predicted*((defender.properties>>8)&15))>>4)+3;
  PUBLIC_REQUIRE(F0884_WORLD_AwardSkillExperience_Compat(&expected,0,route.skillIndex,xp,0,&marker)>=0,"detached source damage XP owner");
 }
 (void)F0732_COMBAT_RngRandom_Compat(&expected.masterRng,predicted?4:2);
 unsigned expectedFinalRng=expected.masterRng.seed;
 DM1_ActionF0407BeginInputPc34 beginInput={0};DM1_ActionF0407BeginPlanPc34 begin;
 beginInput.actionIndex=actions[row];beginInput.currentStamina=100;beginInput.maximumStamina=100;beginInput.currentHealth=100;beginInput.gameTick=before;
 PUBLIC_REQUIRE(dm1_v1_action_begin_plan_f0407_pc34(&beginInput,&begin),"source action cooldown metadata");
 PUBLIC_REQUIRE(M11_GameView_TriggerActionRow(&state,row),"public native action-row input executes");
 fprintf(stderr,"M11 %s row%d action%d native%d damage%d/%d GT%u->%u RNG%08x groupHP%d raw%d\n",name,row,actions[row],native,initialHP-g.health[0],predicted,before,state.world.gameTick,state.world.masterRng.seed,g.health[0],rd(rawG+6));
 PUBLIC_REQUIRE(initialHP-g.health[0]==predicted,"public M11 actually used the admitted source or legacy damage path");
 PUBLIC_REQUIRE(g.health[0]==rd(rawG+6)&&g.next==rd(rawG)&&pad.next==(THING_TYPE_GROUP<<10)&&state.world.creatureAICount==1,"raw/typed/live physical group owner survives nonlethal public action");
 PUBLIC_REQUIRE(state.world.gameTick==before+(predicted>0),"actual F0407 StopWaiting result owns exactly its one input phase");
 PUBLIC_REQUIRE(state.world.masterRng.seed==expectedFinalRng,"full public source/legacy RNG equals explicit original nonkill tail");
 int duration=predicted?begin.disabledTicks:(begin.disabledTicks>>1);
 int c11=0;
 for(int e=0;e<state.world.timeline.count;++e) {
  const struct TimelineEvent_Compat* ev=state.world.timeline.events+e;
  if(ev->kind==TIMELINE_EVENT_ENABLE_CHAMPION_ACTION) {
   PUBLIC_REQUIRE(ev->aux0==DM1_EVENT_ENABLE_CHAMPION_ACTION&&ev->aux2==DM1_EVENT_ENABLE_CHAMPION_ACTION&&ev->aux4==0&&ev->fireAtTick==before+(unsigned)duration,"source C11 commandT+duration remains native owner");++c11;
  }
 }
 PUBLIC_REQUIRE(c11==1&&state.actionDisabledTicks[0]==duration-(predicted>0),"one source cooldown, projected only after the actual input phase");
 ok=1;
cleanup:
 if(initialized)M11_GameView_Shutdown(&state);
 return ok;
}
#undef PUBLIC_REQUIRE
int main(void){int ok=1;
 ok&=public_case("pc34-en","fa6b1aa29e191418713bf2cda93d962e",1,8);
 ok&=public_case("amiga36-legacy","7f9458e4a3972d06e649a6fa85a7f34b",0,8);
 ok&=public_case("unknown-legacy","00000000000000000000000000000000",0,8);
 ok&=public_case("pc34-en-SLASH","fa6b1aa29e191418713bf2cda93d962e",1,13);
 return !ok;
}
