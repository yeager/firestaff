#define F0231_OWNER_LIBRARY
#include "dm1_native_melee_owner_fixture_pc34.h"
static int vorpal_case(int native,int wounds,int* damageOut) {
 const char*name=native?"native-Vorpal-Ghost":"legacy-Vorpal-Ghost";
 setup(0);w.party.champions[0].wounds=wounds;weapons[1].next=THING_NONE;word(rawW+4,THING_NONE);
 weapons[0].type=16;word(rawW+2,16);
 g.creatureType=8;rawG[4]=8;map.allowedCreatureTypes[0]=8;g.health[0]=1000;word(rawG+6,1000);
 w.party.champions[0].direction=1;
 REQUIRE(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&w),"native owner table");
 REQUIRE(F0195_DM1_GROUP_AddAllActiveGroups_Compat(&w)==1,"native Ghost physical/active C04 owner");
 int icon=dm1_v1_dungeon_get_object_icon_index_pc34(&t,THING_TYPE_WEAPON<<10,1);
 REQUIRE(icon==40,"real native Vorpal subtype16 maps to source F0033 icon40");
 static struct GameWorld_Compat expected;expected=w;
 DM1_WeaponInfo weapon;struct WeaponProfile_Compat profile;
 struct CombatantChampionSnapshot_Compat attacker;struct CombatantCreatureSnapshot_Compat defender;
 DM1_MeleeF0231ResolveRuntimeInputPc34 ri={0};DM1_MeleeF0231ResolveRuntimePlanPc34 resolved;
 REQUIRE(dm1_weapon_info_pc34(16,&weapon)&&
   orch_build_cmd_attack_weapon_profile_compat(&weapon,native?icon:16,DM1_ACTION_SWING,4,&profile)&&
   orch_build_cmd_attack_champion_snapshot_compat(&expected,0,&weapon,16,1,4,native,&attacker)&&
   F0888_ORCH_GetCreatureSnapshot_Compat(&expected,0,0,0,&defender),"actual source weapon/target snapshots");
 REQUIRE(!!(profile.hitProbability&0x8000)==native,"native F0402 icon flag and unchanged legacy raw-subtype compatibility");
 ri.groupCount=1;
 if(native) {
  /* Independently assemble the source bridge inputs. In particular do not
   * call M10's context builder: that would conceal a wrong native wound bit. */
  DM1_MeleeNativeSourceInputPc34 src={0};struct DungeonViewLight_Compat light;
  const struct ChampionState_Compat* ch=&expected.party.champions[0];
  REQUIRE(F0890b_ORCH_ComputeDungeonViewLight_Compat(&expected,&light),"source palette owner");
  src.currentDexterity=ch->attributes[CHAMPION_ATTR_DEXTERITY];src.load=ch->load;
  src.maximumLoad=F0309_CHAMPION_GetMaximumLoadForSource_Compat(ch,-1,0);
  src.paletteIndex=light.paletteIndex;src.strength.championStrength=ch->attributes[CHAMPION_ATTR_STRENGTH];
  src.strength.currentStamina=ch->stamina.current;src.strength.maximumStamina=ch->stamina.maximum;
  src.strength.hasActionHandWeapon=1;src.strength.weaponStrength=weapon.strength;
  REQUIRE(dm1_v1_dungeon_get_object_weight_f0140_pc34(&t,THING_TYPE_WEAPON<<10,&src.strength.objectWeight),"real native F0140 weapon weight");
  src.strength.weaponSkillBonus=F0888_ORCH_GetChampionF0312SkillBonus_Compat(&expected,0,weapon.weaponClass);
  src.strength.actionHandWounded=(wounds&0x0002)!=0;attacker.actionHandIcon=icon;
  REQUIRE(dm1_v1_melee_resolve_runtime_f0231_for_source_pc34(&attacker,&profile,&defender,&expected.masterRng,&ri,&src,&resolved),"independent source bridge prediction");
  fprintf(stderr,"BRIDGE wounds%04x maxLoad%d handWounded%d\n",wounds,src.maximumLoad,src.strength.actionHandWounded);
 } else REQUIRE(orch_resolve_cmd_melee_runtime_compat(&expected,0,0,&weapon,1,&attacker,&profile,&defender,&ri,&resolved),"detached legacy kernel prediction");
 int damage=resolved.combatResult.damageApplied;struct LevelUpMarker_Compat marker;
 if(damage) {
  int xp=((damage*((defender.properties>>8)&15))>>4)+3;
  REQUIRE(F0884_WORLD_AwardSkillExperience_Compat(&expected,0,4,xp,0,&marker)>=0,"detached exact XP owner");
 }
 int cost=F0732_COMBAT_RngRandom_Compat(&expected.masterRng,damage?4:2)+(damage?4:2);
 struct TickInput_Compat input={0};struct TickResult_Compat result={0};
 input.command=CMD_ATTACK;input.reserved2=CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID|DM1_ACTION_SWING;
 REQUIRE(native?F0888_ORCH_ApplyPlayerInputForSourceMeleePc34_Compat(&w,&input,&result):F0888_ORCH_ApplyPlayerInput_Compat(&w,&input,&result),"real public source/legacy attack");
 fprintf(stderr,"VORPAL native%d damage%d/%d RNG%08x/%08x HP%u raw%u\n",native,1000-g.health[0],damage,w.masterRng.seed,expected.masterRng.seed,g.health[0],rd(rawG+6));
 REQUIRE(g.health[0]==1000-damage&&rd(rawG+6)==g.health[0]&&g.next==rd(rawG)&&g.next==THING_ENDOFLIST&&pad.next==(THING_TYPE_GROUP<<10)&&w.creatureAICount==1,"one real nonmaterial C04 owner receives exactly its source damage");
 REQUIRE(w.masterRng.seed==expected.masterRng.seed&&w.party.champions[0].stamina.current==100-cost,"exact source flag admission RNG/XP/stamina ordering");
 *damageOut=damage;return 1;
}
int main(void){int native=-1,legacy=-1,hand=-1,other=-1,legs=-1;int ok=vorpal_case(1,0,&native);ok&=vorpal_case(0,0,&legacy);ok&=vorpal_case(1,0x0002,&hand);ok&=vorpal_case(1,0x0008,&other);ok&=vorpal_case(1,0x0010,&legs);return !(ok&&native>0&&legacy==0&&hand>=0&&other>=0&&legs>=0);}
