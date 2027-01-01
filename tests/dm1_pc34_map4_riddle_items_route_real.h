/* Natural campaign continuation from map4(1,8,W) to map5(6,20,E).
 * The 25 existing carried lifetimes and separately owned Stars are conserved.
 * Original Bow49/Mirror134/BlueGem129/GoldCoin127 cross the real exit;
 * the next Riddle Room itself is deliberately outside this checkpoint. */
#ifndef DM1_PC34_MAP4_RIDDLE_ITEMS_ROUTE_REAL_H
#define DM1_PC34_MAP4_RIDDLE_ITEMS_ROUTE_REAL_H
#include "dm1_pc34_map4_native_navigation_real.h"
#include "dm1_pc34_des_ven_cast_real.h"
#include "dm1_pc34_map4_bow_mirror_route_real.h"
#include "dm1_pc34_map4_closed_grate_poison_real.h"
#include "dm1_pc34_map4_treasure_exit_route_real.h"
/* A hurt party sleeps while nothing is near, as a player would. */
static int dm1m4_nearest_group(const M11_GameViewState *s,int map,int x,int y)
{
 int best=64;
 for(int gx=0;gx<s->world.dungeon->maps[map].width;gx++)
  for(int gy=0;gy<s->world.dungeon->maps[map].height;gy++)
   if(dm1m4_group(s,map,gx,gy)>=0){int d=abs(gx-x)+abs(gy-y);if(d<best)best=d;}
 return best;
}
static int dm1_rested(const M11_GameViewState *s)
{
 for(int i=0;i<3;i++){
  if(s->world.party.champions[i].hp.current*5<s->world.party.champions[i].hp.maximum*4||
     /* Deep down the fireballs decide a fight: sleep until nearly full. */
     (s->world.party.mapIndex>=8?
      s->world.party.champions[i].mana.current*10<s->world.party.champions[i].mana.maximum*9:
      s->world.party.champions[i].mana.current*2<s->world.party.champions[i].mana.maximum))return 0;
  /* A tired fighter strikes at little more than half strength (F0306). */
  if(s->world.party.mapIndex>=8&&
      s->world.party.champions[i].stamina.current*3<s->world.party.champions[i].stamina.maximum*2)return 0;
  }
 return 1;
}
/* Without stamina, food or water sleep only takes health (F0331). */
static int dm1_starving(const M11_GameViewState *s)
{
 for(int i=0;i<3;i++){
  const struct ChampionState_Compat *c=&s->world.party.champions[i];
  if(c->hp.current&&!c->stamina.current&&((int16_t)c->food<0||(int16_t)c->water<0))return 1;
 }
 return 0;
}
static int dm1_rest_while_safe(M11_GameViewState *s,int map)
{
 int x=s->world.party.mapX,y=s->world.party.mapY;
 unsigned start=s->world.gameTick;
 if(dm1_rested(s)||dm1m4_nearest_group(s,map,x,y)<4||(s->world.party.mapIndex>=7&&dm1_starving(s)))return 1;
 if(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)==M11_GAME_INPUT_IGNORED||!s->resting)return 0;
 while(s->world.gameTick-start<2048&&s->resting&&dm1m4_nearest_group(s,map,x,y)>=4&&dm1iron_party_alive(s)){
  if(dm1_rested(s))break;
  if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)return 0;
  if(s->world.party.mapIndex>=7&&dm1_starving(s))break;
 }
 if(s->resting&&(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)==M11_GAME_INPUT_IGNORED||s->resting))return 0;
 fprintf(stderr,"Map%d rest T%u->%u food%d/%d/%d water%d/%d/%d stamina%u/%u/%u HP%u/%u/%u mana%u/%u/%u nearest%d\n",map,start,s->world.gameTick,
  (int16_t)s->world.party.champions[0].food,(int16_t)s->world.party.champions[1].food,(int16_t)s->world.party.champions[2].food,
  (int16_t)s->world.party.champions[0].water,(int16_t)s->world.party.champions[1].water,(int16_t)s->world.party.champions[2].water,
  s->world.party.champions[0].stamina.current,s->world.party.champions[1].stamina.current,s->world.party.champions[2].stamina.current,
  s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,
  s->world.party.champions[0].mana.current,s->world.party.champions[1].mana.current,s->world.party.champions[2].mana.current,
  dm1m4_nearest_group(s,map,x,y));
 return dm1iron_party_alive(s);
}
/* Sleep first: waking at a fixed tick would undo the wait of a retry. */
static int dm1rest_checkpoint(M11_GameViewState *s,const char *place,int attempts,int wait)
{
 if(dm1retry_active())(void)dm1_rest_while_safe(s,s->world.party.mapIndex);
 return dm1retry_checkpoint(s,place,attempts,wait);
}
static int dm1_pc34_map4_riddle_items_route_real(M11_GameViewState *s,unsigned char *fb)
{
 dm1m4_plate547_entries=0;dm1m4_plate547_last_command=dm1m4_plate547_last_due=0;
 if(getenv("FIRESTAFF_TEST_DM1_EARLY_COMBAT_ASSIST")&&
    !dm1fd_apply_early_combat_assist_for_test(s,"map4-campaign-route"))return 0;
 M4_REQUIRE(pose(s,4,1,8,3)&&dm1wt_poison(s),"resume only the actual proven map4 checkpoint");dm1m4_frontier(s);
 if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")){
  M4_REQUIRE(dm1_rest_while_safe(s,4),"the party sleeps beside the map4 stairs");
  unsigned hp=s->world.party.champions[1].hp.current;
  unsigned wuufMana=s->world.party.champions[2].mana.current;
  uint32_t tick=s->world.gameTick;
  uint64_t cursor=s->world.dm1RuntimeEventSequence;
  int hurt=hp<s->world.party.champions[1].hp.maximum;
  /* The play before this point decides what is left: a prepared dose is
   * drunk, an empty flask is filled when WUUF can pay for it. */
  if(hurt&&s->world.things->potions[21].type==14)
   M4_REQUIRE(dm1cavern_drink_ready_vi(s,fb,1)&&s->world.party.champions[1].hp.current>hp,
    "the exhausted fighter drinks the dose carried from map3");
  else if(hurt&&s->world.things->potions[21].type==20&&wuufMana>=4)
   M4_REQUIRE(dm1prisoner_prepare_potion(s,fb,1)&&dm1prisoner_tail_events(s,cursor)&&
   s->world.party.champions[2].mana.current==wuufMana-4&&
   dm1cavern_drink_ready_vi(s,fb,1)&&
   s->world.party.champions[1].hp.current>hp&&
   s->world.things->potions[21].type==20&&
   dm1cavern_owners(s,0x2015)==1&&dm1wt_poison(s),
   "normal-resource map4 arrival pays one original Lo Vi for the exhausted fighter");
  fprintf(stderr,"Map4 normal paid Vi fighterHP%u->%u WUUFmana%u->%u T%u->%u\n",
   hp,s->world.party.champions[1].hp.current,wuufMana,
   s->world.party.champions[2].mana.current,tick,s->world.gameTick);
  hp=s->world.party.champions[1].hp.current;
  unsigned iaidoMana=s->world.party.champions[1].mana.current;
  int healingLevel=M11_GameView_GetSkillLevel(s,1,13),power=0,viCost=0;
  static const int multiplier[6]={8,12,16,20,24,28};
  for(int candidate=1;candidate<=6;candidate++){
   int runeCost=(3*multiplier[candidate-1])>>3;
   if(healingLevel>=candidate+1&&candidate+runeCost<=(int)iaidoMana){power=candidate;viCost=candidate+runeCost;}
  }
  tick=s->world.gameTick;
  if(power>0&&hp<s->world.party.champions[1].hp.maximum&&s->world.things->potions[21].type==20)
  M4_REQUIRE(dm1prisoner_emergency_iaido_vi(s,fb,UINT32_MAX)&&
   s->world.party.champions[1].mana.current==iaidoMana-viCost&&
   dm1cavern_drink_ready_vi(s,fb,1)&&
   s->world.party.champions[1].hp.current>hp&&
   s->world.things->potions[21].type==20&&
   dm1cavern_owners(s,0x2015)==1&&dm1wt_poison(s),
   "normal-resource map4 arrival pays one caster1 Vi for the exhausted fighter");
  fprintf(stderr,"Map4 normal paid caster1 Vi fighterHP%u->%u IAIDOmana%u->%u T%u->%u\n",
   hp,s->world.party.champions[1].hp.current,iaidoMana,
   s->world.party.champions[1].mana.current,tick,s->world.gameTick);
 }
 unsigned short retained[3*CHAMPION_SLOT_COUNT];int retainedCount=0;for(int h=0;h<3;h++)for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++){unsigned short t=s->world.party.champions[h].inventory[slot];if(t!=THING_NONE){M4_REQUIRE(dm1cavern_owners(s,t)==1,"every original carried owner is authentic before the Bow/Mirror excursion");retained[retainedCount++]=t;}}

 fprintf(stderr,"Map4 actual carried inventory lifetimes%d before riddle-items excursion\n",retainedCount);
 M4_REQUIRE(dm1m4_bow_mirror_route(s,fb),"actual upper Bow shortcut and original Mirror portal puzzle");
 for(int k=0;k<retainedCount;k++)M4_REQUIRE(dm1cavern_owners(s,retained[k])==1,"the actual shortcut and Mirror puzzle preserve every original carried owner");
 M4_REQUIRE(dm1cavern_owners(s,0x287c)==1&&dm1cavern_owners(s,0x28fe)==1&&dm1cavern_owners(s,0x143d)==1&&dm1cavern_owners(s,0x2015)==1&&chain_has(s,2,17,4,0x1462)&&dm1cavern_owners(s,0x1462)==1&&chain_has(s,3,7,5,0x144a)&&dm1cavern_owners(s,0x144a)==1,"actual Gold/Ra/Teowand/flask and both separately owned Stars are never spent or duplicated");
 dm1m4_frontier(s);fprintf(stderr,"Map4 actual Bow/Mirror and western Door44 frontier GT%u\n",s->world.gameTick);
 M4_REQUIRE(dm1m4_closed_grate_poison(s,fb),"actual native Door44/Couatl frontier");
 M4_REQUIRE(dm1m4_blue_gem_route(s,fb),"actual store lever/pit/doors/BlueGem progression");
 M4_REQUIRE(dm1m4_treasure_exit(s,fb),"actual four riddle items, pit return, Door60 and map5 handoff");
 for(int k=0;k<retainedCount;k++)M4_REQUIRE(dm1cavern_owners(s,retained[k])==1,"native ranged spell use retains every pre-existing equipment/key/flask lifetime");return 1;
}
#undef M4_REQUIRE

#endif
