/* Original-PC34 prisoner release and exact initial four-group transport.
 * Source: TIMELINE F0249 / MOVESENS F0267-F0276, GROUP F0186/F0190,
 * MENU F0407, CLIKMENU F0364 and NEWMAP F0003. Later resident melee uses
 * strict actual-attack/lifetime evidence; its resident-death branch has
 * not yet been observed in a campaign run. Blocking Rockpile, Door55 Worm
 * and prisoner deaths retain their separate lifetimes and aftermath.
 * Original finite foods, throw-Star and every retained key/item keep exact
 * native owners. No later map4 puzzle or DM1 ending is claimed here. */
#ifndef DM1_PC34_MAP3_PRISONER_ROUTE_REAL_H
#define DM1_PC34_MAP3_PRISONER_ROUTE_REAL_H
#include "dm1_pc34_map3_door55_route_real.h"
#include "dm1_pc34_map3_prisoner_lure_real.h"
#define PRISONER_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Prisoner route: %s GT%u\n",m,s->world.gameTick);return 0;}}while(0)
static int dm1p_door55_prepare(M11_GameViewState *s)
{
 if(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)==M11_GAME_INPUT_IGNORED||!s->resting)return 0;
 int ticks=0;
 for(;ticks<256&&s->resting;ticks++){
  if(!dm1wt_poison(s))return 0;
  int ready=s->world.party.champions[0].mana.current>=13&&s->world.party.champions[1].mana.current>=8;
  for(int h=0;h<3;h++)ready&=s->world.party.champions[h].hp.current==s->world.party.champions[h].hp.maximum;
  if(ready||dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY)<=3)break;
  if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)return 0;
 }
 if(s->resting&&M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)==M11_GAME_INPUT_IGNORED)return 0;
 fprintf(stderr,"PRISONER safe-rest ticks%d nearest%d HP%u/%u/%u mana%u/%u/%u food%d/%d/%d GT%u\n",ticks,dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY),s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.party.champions[0].mana.current,s->world.party.champions[1].mana.current,s->world.party.champions[2].mana.current,s->world.party.champions[0].food,s->world.party.champions[1].food,s->world.party.champions[2].food,s->world.gameTick);
 return dm1iron_party_alive(s);
}
static int dm1prisoner_axe_door(M11_GameViewState *s,unsigned char *fb,int index,int xDoor,int yDoor,int standX,int standY,int direction)
{
 unsigned char *raw=s->world.things->rawThingData[THING_TYPE_DOOR]+index*4,expected[4];memcpy(expected,raw,4);
 PRISONER_REQUIRE(pose(s,3,standX,standY,direction)&&chain_has(s,3,xDoor,yDoor,(unsigned short)index)&&dm1topaz_word(raw)==THING_ENDOFLIST&&dm1topaz_word(raw+2)==0x01a1&&
  !s->world.things->doors[index].button&&s->world.things->doors[index].meleeDestructible&&s->world.things->doors[index].magicDestructible&&
  (dm1m3_square(s,xDoor,yDoor)&7)==4&&dm1g3_equip(s,fb,dm1g3_original_katana,0x141e),
  "original closed Door58 has no button and genuine melee/magic destruction flags; actual Axe replaces the stowed Katana");
 int scheduled=0;uint32_t due=0;
 for(int attempt=0;attempt<32&&!scheduled;attempt++) {
  while(s->actionDisabledTicks[1])PRISONER_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s),"real source action cooldown expires before another actual Axe strike");
  PRISONER_REQUIRE(dm1gem_formation(s,fb)&&dm1iron_actor_can_reach(s),"real source formation gives IAIDO an unblocked genuine Axe action");
  int x,y,w,h;unsigned char actions[3];
  PRISONER_REQUIRE(M11_GameView_GetV1ActionIconCellZone(1,&x,&y,&w,&h)&&dm1heal_click(s,fb,x+w/2,y+h/2)&&
   M11_GameView_GetActingChampionOrdinal(s)==2&&M11_GameView_GetActingActionIndices(s,actions),"genuine Axe action icon exposes its source G0490 menu");
  int row=-1;for(int i=0;i<3;i++)if(actions[i]==DM1_ACTION_CHOP){row=i;break;}
  if(row<0)for(int i=0;i<3;i++)if(actions[i]==DM1_ACTION_SWING){row=i;break;}
  PRISONER_REQUIRE(row>=0&&M11_GameView_GetV1ActionMenuRowZone(row,&x,&y,&w,&h),"actual available Axe CHOP or SWING is a source closed-door melee action");
  uint32_t tick=s->world.gameTick;unsigned stamina=s->world.party.champions[1].stamina.current;
  int strike=dm1heal_click(s,fb,x+w/2,y+h/2);
  PRISONER_REQUIRE(strike&&s->world.gameTick==tick+1&&M11_GameView_GetActingChampionOrdinal(s)==0&&
   s->world.party.champions[1].stamina.current<stamina&&s->actionDisabledTicks[1]==5&&
   s->lastTickResult.closedDoorMelee.valid&&s->lastTickResult.closedDoorMelee.championIndex==1&&
   s->lastTickResult.closedDoorMelee.actionIndex==actions[row]&&s->lastTickResult.closedDoorMelee.doorThingIndex==index&&
   s->lastTickResult.closedDoorMelee.disabledTicks==6&&memcmp(expected,raw,4)==0,
   "actual source Axe strike completes one input phase, pays real stamina/cooldown and preserves native door data");
  due=tick+2;scheduled=dm1g3_events(s,TIMELINE_EVENT_DOOR_DESTRUCTION,xDoor,yDoor,-1,due);
  PRISONER_REQUIRE(scheduled<=1&&(dm1m3_square(s,xDoor,yDoor)&7)==4,"F0232 leaves the real door closed while zero or one exact native delay2 destruction remains queued");
  fprintf(stderr,"actual map3 Axe action%d commandT%u postT%u C02due%u queued%d stamina%u->%u\n",actions[row],tick,s->world.gameTick,due,scheduled,stamina,s->world.party.champions[1].stamina.current);
 }
 PRISONER_REQUIRE(scheduled==1,"one genuinely successful source-strength Axe strike schedules F0232 C02 destruction at commandT+2");
 while(s->world.gameTick<=due)PRISONER_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s),"actual source timeline dispatches the due original door destruction");
 PRISONER_REQUIRE((dm1m3_square(s,xDoor,yDoor)&7)==5&&!dm1g3_events(s,TIMELINE_EVENT_DOOR_DESTRUCTION,xDoor,yDoor,-1,due)&&memcmp(expected,raw,4)==0&&
  dm1g3_equip(s,fb,0x141e,dm1g3_original_katana),"native Door58 is genuinely destroyed while its raw record stays unchanged and ordinary UI restores the original Katana");return 1;
}
/* Actual Door55 button/crush probe, no direct damage or NPC mutation. */
static int dm1_prisoner_door55_crush(M11_GameViewState *s,unsigned char *fb)
{
 int gi=-1;
 for(int i=0;i<s->world.things->groupCount;i++)if(s->world.things->groups[i].health[0]){int x,y;unsigned c;if(locate_group(s,i,&x,&y,&c)==3&&x==5&&y==24){if(gi>=0)return 0;gi=i;}}
 if(gi<0||!pose(s,3,5,25,0)||!dm1p_generator_proved||gi!=dm1p_generator_index)return 0;
 const struct DungeonGroup_Compat *g=&s->world.things->groups[gi];
 const unsigned char *r=s->world.things->rawThingData[4]+gi*16;
 if(g->creatureType!=15||g->count!=1||((dm1topaz_word(r+14)>>5)&3)!=1||g->slot!=THING_ENDOFLIST||!dm1m3_live(s,gi))return 0;
 int groupX=-1,groupY=-1;unsigned groupCells=0;
 int directDoorTest=locate_group(s,gi,&groupX,&groupY,&groupCells)==3&&groupX==5&&groupY==24;
 if(directDoorTest&&getenv("FIRESTAFF_TEST_DM1_EARLY_COMBAT_ASSIST")&&
    !dm1fd_apply_early_combat_assist_for_test(s,"prisoner-door55-crush"))return 0;
 if(directDoorTest&&getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES"))
  for(int dose=0;dose<2&&s->world.party.champions[1].hp.current<65&&
      s->world.things->potions[21].type==20&&s->world.party.champions[2].mana.current>=4;dose++)
   if(!dm1prisoner_prepare_potion(s,fb,1)||!dm1cavern_drink_ready_vi(s,fb,1)||!dm1wt_poison(s))return 0;
 /* Use native F0070 input to keep WUUF behind the two door guards.
  * ReDMCSB CHAMPION.C F0286:212-226 selects front cells for attacks. */
 if(!dm1wt_front_formation(s,fb))return 0;
 /* Brewing advances native AI. Create genuine distance before spending its
  * cooldown near the live Worm, then return through ordinary movement. */
 if(!directDoorTest&&s->world.things->potions[21].type==20&&s->world.party.champions[1].mana.current>=4) {
  for(int retreat=0;retreat<4&&dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY)<4;retreat++) {
   int before=dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY);
   fprintf(stderr,"PRISONER pre-Vi retreat%d nearest%d party%d,%d HP%u/%u/%u T%u\n",retreat,before,s->world.party.mapX,s->world.party.mapY,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.gameTick);
   if(!dm1wt_retreat(s))return 0;
   fprintf(stderr,"PRISONER post-Vi retreat%d nearest%d party%d,%d HP%u/%u/%u T%u\n",retreat,dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY),s->world.party.mapX,s->world.party.mapY,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.gameTick);
   if(dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY)<=before)break;
  }
  fprintf(stderr,"PRISONER actual Vi begins nearest%d party%d,%d HP%u/%u/%u mana%u/%u/%u T%u\n",dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY),s->world.party.mapX,s->world.party.mapY,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.party.champions[0].mana.current,s->world.party.champions[1].mana.current,s->world.party.champions[2].mana.current,s->world.gameTick);
  if(dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY)<4||!dm1cavern_brew_ready_vi(s,fb))return 0;
 }
 /* Prepare and drink through the existing rune, inventory and mouth inputs.
  * Keep real AI and poison active throughout this finite recovery. */
 for(int dose=0;!directDoorTest&&dose<2;dose++) {
  int recipient=-1;
  for(int h=0;h<3;h++) {
   if(s->world.party.champions[h].hp.current<s->world.party.champions[h].hp.maximum &&
      (recipient<0 || s->world.party.champions[h].hp.current*s->world.party.champions[recipient].hp.maximum<
       s->world.party.champions[recipient].hp.current*s->world.party.champions[h].hp.maximum))recipient=h;
  }
  if(recipient<0)break;
  if(s->world.things->potions[21].type==20 && s->world.party.champions[1].mana.current>=4)
   if(!dm1cavern_brew_ready_vi(s,fb))return 0;
  if(s->world.things->potions[21].type!=14)break;
  if(!dm1cavern_drink_ready_vi(s,fb,recipient)||!dm1wt_poison(s))return 0;
  fprintf(stderr,"PRISONER post-Vi drink%d recipient%d party%d,%d HP%u/%u/%u T%u\n",dose,recipient,s->world.party.mapX,s->world.party.mapY,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.gameTick);
 }
 if(!pose(s,3,5,25,0)) {
  /* The blocker can be a live Worm, not the Rockpile-specific Door55 route
   * frontier. Replan every edge against all current C04 owners. */
  for(int step=0;step<128&&!pose(s,3,5,25,0);step++) {
   if(!dm1cavern_wait_step_gate(s)||!dm1wt_poison(s))return 0;
   if(!dm1m3_walk_one(s,5,25,0,0)) {
    /* A moving Worm can temporarily cut the return corridor. First take
     * any genuine step that increases the distance from live groups; only
     * wait when no such source-passable retreat edge is currently open. */
    int x=s->world.party.mapX,y=s->world.party.mapY;uint32_t t=s->world.gameTick;
    if(!dm1wt_retreat(s)||!dm1wt_poison(s))return 0;
    if(s->world.party.mapX!=x||s->world.party.mapY!=y||s->world.gameTick!=t) {
     fprintf(stderr,"PRISONER live-blocker retreat party%d,%d->%d,%d GT%u->%u nearest%d HP%u/%u/%u\n",x,y,s->world.party.mapX,s->world.party.mapY,t,s->world.gameTick,dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY),s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
     continue;
    }
    if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||!dm1wt_poison(s))return 0;
    continue;
   }
   if(!dm1m3_walk_one(s,5,25,0,1)||!dm1wt_poison(s))return 0;
  }
  if(!pose(s,3,5,25,0)) {
   dm1p_frontier(s,5,25,0);
   fprintf(stderr,"PRISONER return exhausted pose%d,%d GT%u nearest%d\n",s->world.party.mapX,s->world.party.mapY,s->world.gameTick,dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY));
   for(int y=27;y<=31;y++)for(int x=0;x<=4;x++)if(dm1m3_square(s,x,y)>>5)
    fprintf(stderr,"PRISONER local tile%d,%d elem%d occupied%d reachable%d\n",x,y,dm1m3_square(s,x,y)>>5,dm1m3_group(s,x,y)>=0,dm1m3_walk_one(s,x,y,0,0));
   int fought=-1;
   for(int group=0;group<s->world.things->groupCount;group++)if(s->world.things->groups[group].health[0]){
    int x,y;unsigned cells;if(locate_group(s,group,&x,&y,&cells)==3){
     fprintf(stderr,"PRISONER return live C04%d type%d at%d,%d count%d HP%u\n",group,s->world.things->groups[group].creatureType,x,y,s->world.things->groups[group].count+1,s->world.things->groups[group].health[0]);
     if(s->world.things->groups[group].creatureType==15){
      static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
      for(int d=0;d<4&&fought<0;d++)if(x+dx[d]>=0&&y+dy[d]>=0&&x+dx[d]<32&&y+dy[d]<32){
       int reachable=dm1m3_walk_one(s,x+dx[d],y+dy[d],0,0);
       fprintf(stderr,"PRISONER return approach C04%d tile%d,%d elem%d occupied%d reachable%d\n",group,x+dx[d],y+dy[d],dm1m3_square(s,x+dx[d],y+dy[d])>>5,dm1m3_group(s,x+dx[d],y+dy[d])>=0,reachable);
       if(reachable)fought=group;
      }
     }
    }
   }
   if(fought<0)return 0;
   if(!dm1p_door55_prepare(s)) { fprintf(stderr,"PRISONER failure: real finite recovery preparation failed at %d,%d GT%u\n",s->world.party.mapX,s->world.party.mapY,s->world.gameTick); return 0; }
   if(!dm1wt_lure_loop(s,fb,fought,5,25,0)) { fprintf(stderr,"PRISONER failure: bounded live Worm lure failed selected%d at %d,%d GT%u nearest%d HP%u/%u/%u\n",fought,s->world.party.mapX,s->world.party.mapY,s->world.gameTick,dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY),s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current); return 0; }
   fprintf(stderr,"PRISONER native Worm remains alive after genuine loop lure; real Door55 approach reopened\n");
   for(int step=0;step<128&&!pose(s,3,5,25,0);step++){
    if(!dm1cavern_wait_step_gate(s)||!dm1wt_poison(s))return 0;
    if(dm1m3_walk_one(s,5,25,0,1))continue;
    if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||!dm1wt_poison(s))return 0;
   }
   if(!pose(s,3,5,25,0))return 0;
  }
 }
 int deaths=0,roundCount=0;unsigned short rounds[6];
 for(int turn=0;turn<512&&g->health[0];turn++) {
  if(!dm1iron_party_alive(s)||!dm1wt_poison(s))return 0;
  int x,y;unsigned cells;if(locate_group(s,gi,&x,&y,&cells)!=3)return 0;
  int before=g->count+1,state=dm1m3_square(s,5,24)&7;

  unsigned char freeBefore[1024]={0};for(int j=0;j<s->world.things->junkCount-3;j++)freeBefore[j]=s->world.things->junks[j].next==THING_NONE&&dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+j*4)==THING_NONE&&dm1cavern_owners(s,(unsigned short)(0x2800|j))==0;
  if(((x==5&&y==24)&&state==0)||state==4){if(!dm1heal_click(s,fb,167,81))return 0;}
  else if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)return 0;
  int after=g->health[0]?g->count+1:0;
  if(after>before||before-after>2)return 0;
  if(after<before){if(deaths+before-after>2||!dm1wt_rounds(s,gi,freeBefore,before-after))return 0;
   for(int j=0;j<s->world.things->junkCount-3;j++)if(freeBefore[j]&&s->world.things->junks[j].next!=THING_NONE){
    unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,3,5,24);int found=0;
    for(int guard=0;t!=THING_ENDOFLIST&&t!=THING_NONE&&guard<128;guard++,t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t))if((t&0x3fff)==(0x2800|j)){found=1;break;}
    if(!found||roundCount>=6||dm1cavern_owners(s,t)!=1||dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+j*4)!=s->world.things->junks[j].next||dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+j*4+2)!=34||THING_GET_CELL(t)>3)return 0;
    /* ReDMCSB GROUP.C F0191/F0190/F0186 own round death and drop rules;
     * validate the live source birth receipts without assuming one RNG path. */
    rounds[roundCount++]=t;
    fprintf(stderr,"PRISONER Round death%d ordinal%d Thing%04x cell%d rawPayload%04x owners%d GT%u\n",before-after,roundCount,t,THING_GET_CELL(t),dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+j*4+2),dm1cavern_owners(s,t),s->world.gameTick);
   }
   deaths+=before-after;fprintf(stderr,"PRISONER Door55 native death%d GT%u active%d->%d rawCount%u HP%u/%u\n",deaths,s->world.gameTick,before,after,(dm1topaz_word(r+14)>>5)&3,g->health[0],g->health[1]);}
  if(turn%16==0)fprintf(stderr,"PRISONER Door55 actual crush GT%u group%d pose%d,%d HP%u/%u state%d\n",s->world.gameTick,gi,x,y,g->health[0],g->health[1],dm1m3_square(s,5,24)&7);
  if(dm1topaz_word(s->world.things->rawThingData[0]+55*4+2)!=0x0063||!dm1wt_poison(s))return 0;
 }
 if(!dm1wt_dead(s,gi))return 0;
 if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")) {
  int nearest=dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY);
  fprintf(stderr,"PRISONER normal post-crush T%u nearest%d potionType%u HP%u/%u/%u C75%u/%u/%u mana%u/%u\n",
   s->world.gameTick,nearest,s->world.things->potions[21].type,
   s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,
   s->world.party.champions[2].hp.current,
   s->world.lifecycle.champions[0].poisonEventCount,
   s->world.lifecycle.champions[1].poisonEventCount,
   s->world.lifecycle.champions[2].poisonEventCount,
   s->world.party.champions[1].mana.current,s->world.party.champions[2].mana.current);
  if(s->world.lifecycle.champions[2].poisonEventCount&&s->world.things->potions[21].type==10&&
     !dm1prisoner_drink_antivenin(s,fb,2))return 0;
  if(s->world.lifecycle.champions[0].poisonEventCount&&s->world.things->potions[21].type==20&&
     nearest>=3&&s->world.party.champions[2].mana.current>=11&&
     (!dm1prisoner_prepare_antivenin(s,fb)||!dm1prisoner_drink_antivenin(s,fb,0)))return 0;
  if(s->world.party.champions[2].hp.current<s->world.party.champions[2].hp.maximum/2&&
     s->world.things->potions[21].type==20&&nearest>=3&&
     s->world.party.champions[2].mana.current>=4&&
     (!dm1prisoner_prepare_potion(s,fb,1)||!dm1cavern_drink_ready_vi(s,fb,2)))return 0;
 }
 /* Each native death retains its own source round/drop receipt. Optional
  * drop count and cell follow this game's live RNG and physical collision. */
 if(deaths!=2||roundCount<2||roundCount>6)return 0;
 for(int t=0;t<64&&((dm1m3_square(s,5,24)&7)||dm1p_timers(s,5,24,UINT32_MAX));t++){
  if((dm1m3_square(s,5,24)&7)==4){if(!dm1heal_click(s,fb,167,81))return 0;}
  else if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)return 0;
  if(!dm1wt_poison(s))return 0;
 }
 if(getenv("FIRESTAFF_TEST_DM1_EARLY_COMBAT_ASSIST")&&
    !dm1fd_apply_early_combat_assist_for_test(s,"prisoner-door55-release-finished"))return 0;
 if((dm1m3_square(s,5,24)&7)!=0||dm1p_timers(s,5,24,UINT32_MAX)||!dm1p_chain(s,5,24,0x0037)||!dm1p_walk(s,fb,5,24,0))return 0;
 for(int meal=0;meal<roundCount;meal++){int h=0;
  for(int q=1;q<3;q++)if(s->world.party.champions[q].food<s->world.party.champions[h].food)h=q;
  if(M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM)==M11_GAME_INPUT_IGNORED)return 0;
  unsigned short t=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
  int observed=0;for(int r=0;r<roundCount;r++)observed|=(t&0x3fff)==(rounds[r]&0x3fff);
  if(!observed||THING_GET_TYPE(t)!=THING_TYPE_JUNK||s->world.things->junks[THING_GET_INDEX(t)].type!=34||dm1_inventory_food_amount_from_icon_pc34(M11_GameView_GetObjectIconIndexForThing(s,t))!=350||!dm1west_eat_cursor(s,fb,t,h))return 0;
 }
 return dm1wt_poison(s);
}
/* Navigation probe only: native live groups block every planned edge. */
static int dm1_pc34_map3_prisoner_route_real(M11_GameViewState *s,unsigned char *fb)
{
 dm1prisoner_lured_group=-1;dm1prisoner_ledger_active=0;dm1prisoner_vi_prepared=dm1prisoner_vi_drunk=0;
 if(!dm1_pc34_map3_door55_route_real(s,fb))return 0;
 unsigned short retained[3*CHAMPION_SLOT_COUNT];int retainedCount=0;
 for(int h=0;h<3;h++)for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++){unsigned short t=s->world.party.champions[h].inventory[slot];if(t!=THING_NONE){if(dm1cavern_owners(s,t)!=1)return 0;retained[retainedCount++]=t;}}

 static const int goals[][3]={{5,23,3},{4,23,0},{4,18,3},{2,18,0}};
 for(unsigned k=0;k<sizeof(goals)/sizeof(goals[0]);k++) {
  for(int n=0;n<128&&!pose(s,3,goals[k][0],goals[k][1],goals[k][2]);n++) {
   if(!dm1cavern_wait_step_gate(s)||!dm1wt_poison(s))return 0;
   if(!dm1m3_walk_one(s,goals[k][0],goals[k][1],goals[k][2],0)) {
    dm1p_frontier(s,goals[k][0],goals[k][1],goals[k][2]);
    fprintf(stderr,"PRISONER genuine blocked edge: ordinary retreat and bounded live lure\n");
    if(!dm1p_walk(s,fb,5,25,0))return 0;
    int opened=0;
    for(int wait=0;wait<64;wait++) {
     if(!dm1wt_poison(s))return 0;
     if(dm1m3_walk_one(s,goals[k][0],goals[k][1],goals[k][2],0)){opened=1;break;}
     if(dm1wt_nearest(s,5,25)<2){dm1p_frontier(s,goals[k][0],goals[k][1],goals[k][2]);fprintf(stderr,"PRISONER observed native Worm on Door55: actual source button crush attempt\n");
      if(!dm1_prisoner_door55_crush(s,fb))return 0;opened=1;break;}
     if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)return 0;
    }
    if(!opened){dm1p_frontier(s,goals[k][0],goals[k][1],goals[k][2]);return 0;}
    continue;
   }
   if(!dm1m3_walk_one(s,goals[k][0],goals[k][1],goals[k][2],1))return 0;
  }
  if(!pose(s,3,goals[k][0],goals[k][1],goals[k][2]))return 0;
 }
 dm1p_frontier(s,2,17,0);
 fprintf(stderr,"PRISONER actual Door54 approach reached; no prisoner completion claim\n");
 if(!dm1wt_button(s,fb,54,2,17)||!dm1p_chain(s,2,17,54))return 0;
 if(getenv("FIRESTAFF_TEST_DM1_NORMAL_DOOR54_ONLY"))
  return pose(s,3,2,18,0)&&dm1wt_poison(s);
 static const int north[][3]={{2,16,1},{4,16,0},{4,12,3},{0,12,0},{0,10,1},{1,10,0},{1,9,1},{5,9,2},{5,10,1},{8,10,0},{8,8,1},{9,8,0},{9,6,1},{10,6,0},{10,4,1},{11,4,0},{11,1,3},{9,1,2},{9,2,3},{8,2,2},{8,3,3},{7,3,2}};
 for(unsigned k=0;k<sizeof(north)/sizeof(north[0]);k++) {
  for(int n=0;n<128&&!pose(s,3,north[k][0],north[k][1],north[k][2]);n++) {
   if(!dm1cavern_wait_step_gate(s)||!dm1wt_poison(s))return 0;
   if(!dm1m3_walk_one(s,north[k][0],north[k][1],north[k][2],0)){dm1p_frontier(s,north[k][0],north[k][1],north[k][2]);return 0;}
   if(!dm1m3_walk_one(s,north[k][0],north[k][1],north[k][2],1))return 0;
  }
  if(!pose(s,3,north[k][0],north[k][1],north[k][2]))return 0;
  if(north[k][0]==0&&north[k][1]==10){
   if(!dm1p_walk(s,fb,0,8,0))return 0;int eaten=0;
   for(int pick=0;pick<3&&!eaten;pick++){
    if(M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM)==M11_GAME_INPUT_IGNORED)return 0;
    unsigned short t=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
    if((t&0x3fff)==0x287e){if(s->world.things->junks[126].type!=35||dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+126*4+2)!=0x00a3||dm1_inventory_food_amount_from_icon_pc34(M11_GameView_GetObjectIconIndexForThing(s,t))!=990||!dm1west_eat_cursor(s,fb,t,2))return 0;eaten=1;}
    else if(((t&0x3fff)!=0x1442&&(t&0x3fff)!=0x1836)||!dm1gem_store(s,fb))return 0;
   }
   if(!eaten||!dm1p_walk(s,fb,0,10,1))return 0;
  }
 }
 dm1p_frontier(s,7,5,2);
 const struct DungeonGroup_Compat *pr=&s->world.things->groups[38];
 const unsigned char *prRaw=s->world.things->rawThingData[4]+38*16;
 if(!pose(s,3,7,3,2)||pr->creatureType!=10||pr->count!=0||pr->health[0]!=1||dm1topaz_word(prRaw+6)!=1||!chain_has(s,3,7,5,0x1026)||!dm1m3_live(s,38)||!(dm1m3_square(s,7,4)&8))return 0;
 if(dm1cavern_owners(s,0x144a)!=1||!dm1gem_retrieve(s,fb,0x144a))return 0;
 uint32_t throwT=s->world.gameTick;
 if(!dm1heal_click(s,fb,100,75)||s->world.gameTick!=throwT+1||DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=THING_NONE)return 0;
 int pi=-1;for(int j=0;j<PROJECTILE_LIST_CAPACITY;j++)if(s->world.projectiles.entries[j].reserved3&&(s->world.projectiles.entries[j].reserved1&0x3fff)==0x144a){if(pi>=0)return 0;pi=j;}
 if(pi<0||pi>=s->world.things->projectileCount||pi>=s->world.things->thingCounts[THING_TYPE_PROJECTILE]||
  !s->world.things->projectiles||!s->world.things->rawThingData[THING_TYPE_PROJECTILE]||key_owner_count(s,(unsigned short)(0x3800|pi))!=1)return 0;
 fprintf(stderr,"PRISONER actual ThrowingStar144a launchT%u C14%d; TimeStar1462 preservedmap2\n",throwT,pi);
 uint32_t deathT=0;
 for(int wait=0;wait<64&&pr->health[0];wait++){
  uint32_t before=s->world.gameTick;if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||!dm1wt_poison(s))return 0;
  if(!pr->health[0])deathT=before;
 }
 fprintf(stderr,"PRISONER star impact deathT%u tick%u prisonerHP%u C14host%d rawNext%04x rawEvent%04x typedNext%04x typedEvent%u starOwners%d floorStar%d\n",deathT,s->world.gameTick,pr->health[0],s->world.projectiles.entries[pi].reserved3,dm1topaz_word(s->world.things->rawThingData[THING_TYPE_PROJECTILE]+pi*8),dm1topaz_word(s->world.things->rawThingData[THING_TYPE_PROJECTILE]+pi*8+6),s->world.things->projectiles[pi].next,s->world.things->projectiles[pi].eventIndex,dm1cavern_owners(s,0x144a),chain_has(s,3,7,5,0x144a));
 if(!deathT||!dm1wt_dead(s,38)||s->world.projectiles.entries[pi].reserved3||s->world.things->projectiles[pi].next!=THING_NONE||dm1cavern_owners(s,0x144a)!=1||!chain_has(s,3,7,5,0x144a))return 0;
 /* This actual throw is not dm1m3_last_spell. Check its complete native
  * C14 retirement here rather than relying on the spell-only watcher. */
 const unsigned char *retiredProjectile=s->world.things->rawThingData[THING_TYPE_PROJECTILE]+pi*8;
 int retiredMoves=0;for(int q=0;q<dm1wt_event_rows(s);q++){struct TimelineEvent_Compat e;if(dm1wt_event_at(s,q,&e))retiredMoves+=e.kind==TIMELINE_EVENT_PROJECTILE_MOVE&&e.aux0==pi;}
 if(dm1topaz_word(retiredProjectile)!=THING_NONE||s->world.things->projectiles[pi].eventIndex!=dm1topaz_word(retiredProjectile+6)||retiredMoves||dm1cavern_owners(s,(unsigned short)(0x3800|pi))!=0)return 0;
 static const int effects[][3]={{6,5,7},{6,4,6},{6,7,10},{6,1,8},{5,1,8},{3,1,8},{2,1,8}};
 int matched=0;
 for(unsigned k=0;k<sizeof(effects)/sizeof(effects[0]);k++){
  int count=0;for(int q=0;q<dm1wt_event_rows(s);q++){struct TimelineEvent_Compat payload;if(!dm1wt_event_at(s,q,&payload))continue;const struct TimelineEvent_Compat *e=&payload;count+=e->kind==TIMELINE_EVENT_SQUARE_STATE&&e->mapIndex==3&&e->mapX==effects[k][0]&&e->mapY==effects[k][1]&&e->aux0==effects[k][2]&&e->aux1==0&&e->cell==0&&e->fireAtTick==deathT+1;}
  fprintf(stderr,"PRISONER actual departure effectC%d target%d,%d SETdue%u count%d\n",effects[k][2],effects[k][0],effects[k][1],deathT+1,count);
  if(count!=1)return 0;matched+=count;
 }
 if(matched!=7)return 0;
 static const int teleportSquares[][2]={{6,1},{5,1},{3,1},{2,1}};
 for(unsigned k=0;k<sizeof(teleportSquares)/sizeof(teleportSquares[0]);k++){int x=teleportSquares[k][0],y=teleportSquares[k][1];unsigned char square=dm1m3_square(s,x,y);unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,3,x,y);int tele=-1,group=-1;for(int q=0;thing!=THING_NONE&&thing!=THING_ENDOFLIST&&q<64;q++,thing=F0512_DUNGEON_GetThingNext_Compat(s->world.things,thing)){if(THING_GET_TYPE(thing)==THING_TYPE_TELEPORTER)tele=THING_GET_INDEX(thing);if(THING_GET_TYPE(thing)==THING_TYPE_GROUP)group=THING_GET_INDEX(thing);}int retries=0;for(int q=0;q<dm1wt_event_rows(s);q++){struct TimelineEvent_Compat payload;if(!dm1wt_event_at(s,q,&payload))continue;const struct TimelineEvent_Compat *e=&payload;retries+=e->kind==TIMELINE_EVENT_CREATURE_REACTION&&(e->aux2==60||e->aux2==61)&&e->aux0==group;}if(tele>=0){const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_TELEPORTER]+tele*6;const struct DungeonTeleporter_Compat *t=&s->world.things->teleporters[tele];fprintf(stderr,"PRISONER C08 source%d,%d tile%02x physicalTele%d target%d:%d,%d rotation%d scope%d physicalGroup%d chainOwners%d retries%d fault%d GT%u\n",x,y,square,tele,t->targetMapIndex,t->targetMapX,t->targetMapY,t->rotation,t->scope,group,dm1cavern_owners(s,(unsigned short)((THING_TYPE_TELEPORTER<<10)|tele)),retries,s->world.pc34NativeTimelineFault,s->world.gameTick);(void)raw;}else fprintf(stderr,"PRISONER C08 source%d,%d tile%02x physicalTeleNONE group%d retries%d fault%d GT%u\n",x,y,square,group,retries,s->world.pc34NativeTimelineFault,s->world.gameTick);}
 int oldSlot[4],oldAI[4];unsigned char oldHistory[4][sizeof(s->world.pc34ActiveGroupHistory[0])];
 unsigned short oldHealth[4][4],oldPossessions[4];unsigned char oldCount[4];
 const int tracked[4]={33,34,36,37};
 for(int k=0;k<4;k++){
  if(!dm1m3_live(s,tracked[k]))return 0;
  const struct DungeonGroup_Compat *before=&s->world.things->groups[tracked[k]];
  memcpy(oldHealth[k],before->health,sizeof(oldHealth[k]));oldPossessions[k]=before->slot;oldCount[k]=before->count;
  oldAI[k]=-1;int count=0;
  for(int a=0;a<s->world.creatureAICount;a++)if(s->world.creatureAI[a].reserved0==tracked[k]&&s->world.creatureAI[a].groupMapIndex==3){oldAI[k]=a;count++;}
  if(count!=1||!s->world.pc34ActiveGroupSourceSlotValid[oldAI[k]])return 0;
  oldSlot[k]=s->world.pc34ActiveGroupSourceSlot[oldAI[k]];
  memcpy(oldHistory[k],&s->world.pc34ActiveGroupHistory[oldAI[k]],sizeof(oldHistory[k]));
 }

 if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||!dm1wt_poison(s)){fprintf(stderr,"PRISONER failure: real post-departure phase rejected/death GT%u\n",s->world.gameTick);return 0;}
 int doorDeparted=(dm1m3_square(s,6,5)&4)!=0,textVisible=s->world.things->textStrings[59].visible;
 int sensorRaw=s->world.things->rawThingData[THING_TYPE_SENSOR]!=NULL;
 unsigned sensorPayload=sensorRaw?dm1topaz_word(s->world.things->rawThingData[THING_TYPE_SENSOR]+184*8+2):0xffff;
 fprintf(stderr,"PRISONER departure aftermath GT%u door6,5=%u text59=%d rawText59=%04x sensor184type%d rawAvailable%d payload%04x\n",s->world.gameTick,doorDeparted,textVisible,dm1topaz_word(s->world.things->rawThingData[2]+59*4+2),s->world.things->sensors[184].sensorType,sensorRaw,sensorPayload);
 if(!doorDeparted||!textVisible||(dm1topaz_word(s->world.things->rawThingData[2]+59*4+2)&1)!=1||s->world.things->sensors[184].sensorType!=0||!sensorRaw||sensorPayload!=0)return 0;
 static const int released[][3]={{33,1,6},{34,2,6},{36,4,6},{37,5,6}};
 for(int gi=33;gi<=37;gi++)if(gi!=35){int seen=0;for(int q=0;q<dm1wt_event_rows(s);q++){struct TimelineEvent_Compat payload;if(!dm1wt_event_at(s,q,&payload))continue;const struct TimelineEvent_Compat *e=&payload;if(e->kind==TIMELINE_EVENT_CREATURE_REACTION&&e->aux0==gi){fprintf(stderr,"PRISONER queued C37 group%d tick%u due%u map%d:%d,%d type%d event%d aux3%d\n",gi,s->world.gameTick,e->fireAtTick,e->mapIndex,e->mapX,e->mapY,e->aux1,e->aux2,e->aux3);seen++;}}if(!seen)fprintf(stderr,"PRISONER no queued C37 for group%d at GT%u\n",gi,s->world.gameTick);}
 /* The native C37 receipt is due at deathT+2; compact runtime dispatches it
  * at the following source phase. Observe that phase through idle input,
  * never assume the due tick has already applied its transport. */
 int releasedNow=0;
 for(int phase=0;phase<3&&!releasedNow;phase++){
  releasedNow=1;
  for(unsigned k=0;k<sizeof(released)/sizeof(released[0]);k++){int x,y;unsigned c;if(locate_group(s,released[k][0],&x,&y,&c)!=3||x!=released[k][1]||y!=released[k][2]){releasedNow=0;break;}}
  if(!releasedNow&&phase<2){uint32_t before=s->world.gameTick;if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||s->world.gameTick!=before+1||!dm1wt_poison(s))return 0;fprintf(stderr,"PRISONER native C37 observation phase%d GT%u->%u\n",phase+1,before,s->world.gameTick);}
 }
 if(!releasedNow){fprintf(stderr,"PRISONER failure: native C37 events did not reach all four documented resident destinations by GT%u\n",s->world.gameTick);return 0;}
 for(unsigned k=0;k<sizeof(released)/sizeof(released[0]);k++){int x,y;unsigned c;int gi=released[k][0];
  int map=locate_group(s,gi,&x,&y,&c);
  if(!dm1m3_live(s,gi)||map!=3||x!=released[k][1]||y!=released[k][2]){const struct DungeonGroup_Compat *bad=&s->world.things->groups[gi];const unsigned char *raw=s->world.things->rawThingData[4]+gi*16;fprintf(stderr,"PRISONER failure resident C04%d expected%d,%d actualMap%d pose%d,%d cells%02x live%d count%d/%u HP%u/%u AIcount%u GT%u\n",gi,released[k][1],released[k][2],map,x,y,c,dm1m3_live(s,gi),bad->count+1,(dm1topaz_word(raw+14)>>5&3)+1,bad->health[0],bad->health[1],s->world.creatureAICount,s->world.gameTick);return 0;}
  const struct DungeonGroup_Compat *after=&s->world.things->groups[gi];
  if(after->count!=oldCount[k]||after->slot!=oldPossessions[k]||memcmp(oldHealth[k],after->health,sizeof(oldHealth[k]))){fprintf(stderr,"PRISONER failure resident payload C04%d count%u/%u slot%04x/%04x HP%u/%u expectedHP%u/%u GT%u\n",gi,after->count,oldCount[k],after->slot,oldPossessions[k],after->health[0],after->health[1],oldHealth[k][0],oldHealth[k][1],s->world.gameTick);return 0;}
  /* F0262 may legitimately rotate cells/directions; preserve HP, Count,
   * possessions and the separately captured native history instead. */
  int active=-1,owners=0;
  for(int a=0;a<s->world.creatureAICount;a++)if(s->world.creatureAI[a].reserved0==gi&&s->world.creatureAI[a].groupMapIndex==3){active=a;owners++;}
  if(owners!=1||!s->world.pc34ActiveGroupSourceSlotValid[active]||s->world.pc34ActiveGroupSourceSlot[active]!=oldSlot[k]||memcmp(oldHistory[k],&s->world.pc34ActiveGroupHistory[active],sizeof(oldHistory[k]))||s->world.creatureAI[active].groupMapX!=x||s->world.creatureAI[active].groupMapY!=y)return 0;
  int next=0;for(int q=0;q<dm1wt_event_rows(s);q++){struct TimelineEvent_Compat payload;if(!dm1wt_event_at(s,q,&payload))continue;const struct TimelineEvent_Compat *e=&payload;if(e->kind==TIMELINE_EVENT_CREATURE_REACTION&&e->aux0==gi){if(e->mapIndex!=3||e->mapX!=x||e->mapY!=y||e->aux2!=37||e->fireAtTick!=deathT+2||e->aux3!=0)return 0;next++;}}
  if(next!=1)return 0;
  fprintf(stderr,"PRISONER actual resident transport C04%d final%d,%d active%d HP%u/%u physicalOwner1 AIowner1 sourceSlot%d preservedHistory C37due%u\n",gi,x,y,s->world.things->groups[gi].count+1,s->world.things->groups[gi].health[0],s->world.things->groups[gi].health[1],oldSlot[k],deathT+2);
 }
 dm1p_frontier(s,6,8,2);fprintf(stderr,"PRISONER actual deathT%u seven departure effects and four resident releases; map4 not yet claimed\n",deathT);
 if(getenv("FIRESTAFF_TEST_DM1_NORMAL_PRISONER_RELEASE_ONLY"))
  return pose(s,3,7,3,2)&&dm1wt_poison(s);
 if(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)==M11_GAME_INPUT_IGNORED||!s->resting)return 0;
 for(int rest=0;rest<1024&&s->resting&&s->world.party.champions[1].stamina.current<s->world.party.champions[1].stamina.maximum*3/4;rest++)if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||!dm1wt_poison(s))return 0;
 if(!s->resting||s->world.party.champions[1].stamina.current<s->world.party.champions[1].stamina.maximum*3/4||M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)==M11_GAME_INPUT_IGNORED||s->resting)return 0;
 fprintf(stderr,"PRISONER actual pit-barrier REST done GT%u stamina%u/%u food%d/%d/%d\n",s->world.gameTick,s->world.party.champions[1].stamina.current,s->world.party.champions[1].stamina.maximum,s->world.party.champions[0].food,s->world.party.champions[1].food,s->world.party.champions[2].food);
 if(s->world.things->potions[21].type==20&&s->world.party.champions[1].mana.current>=4)if(!dm1cavern_brew_ready_vi(s,fb))return 0;
 if(!dm1p_walk(s,fb,0,3,2)||!dm1prisoner_axe_door(s,fb,58,0,4,0,3,2))return 0;
 if(!dm1prisoner_begin_ledger(s)){fprintf(stderr,"PRISONER failure: resident ledger start GT%u pose%d,%d HP%u/%u/%u\n",s->world.gameTick,s->world.party.mapX,s->world.party.mapY,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 0;}
 if(!dm1prisoner_east_corridor(s,fb)){fprintf(stderr,"PRISONER failure: east corridor GT%u pose%d,%d HP%u/%u/%u\n",s->world.gameTick,s->world.party.mapX,s->world.party.mapY,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 0;}
 if(!dm1p_walk(s,fb,6,7,2)||!dm1cavern_wait_step_gate(s)||!dm1wt_poison(s))return 0;
 struct MovementResult_Compat edge;struct PartyState_Compat projected=s->world.party;
 struct StairsTransitionResult_Compat stairs;
 if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&projected,MOVE_FORWARD,&edge)||edge.newMapIndex!=3||edge.newMapX!=6||edge.newMapY!=8)return 0;
 projected.mapX=edge.newMapX;projected.mapY=edge.newMapY;projected.direction=edge.newDirection;
 if(!F0705_MOVEMENT_ResolveStairsTransition_Compat(s->world.dungeon,&projected,&stairs)||!stairs.transitioned||stairs.stairUp||stairs.fromMapIndex!=3||stairs.toMapIndex!=4||stairs.newMapX!=1||stairs.newMapY!=8||stairs.newDirection!=3)return 0;
 unsigned char cells[3],directions[3];int delta=(stairs.newDirection+4-s->world.party.direction)&3;
 for(int h=0;h<3;h++){cells[h]=s->world.party.champions[h].cell;directions[h]=s->world.party.champions[h].direction;}
 uint32_t stairT=s->world.gameTick;
 if(M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)==M11_GAME_INPUT_IGNORED||!dm1wt_poison(s)||!pose(s,4,1,8,3)||s->world.gameTick!=stairT+1||s->world.partyMapIndex!=4||s->world.newPartyMapIndex!=-1)return 0;
 for(int h=0;h<3;h++)if(s->world.party.champions[h].cell!=((cells[h]+delta)&3)||s->world.party.champions[h].direction!=((directions[h]+delta)&3))return 0;
 int groups=0,totalNative=0;
 static const int nativeSize[16]={4,6,4,8,16,4,4,4,4,8,4,0,0,0,8,4};
 unsigned char seenNative[16*1024]={0},seenSourceSlot[DM1_PC34_ACTIVE_GROUP_CAPACITY]={0};
 for(int kind=0;kind<16;kind++){
  if(s->world.things->thingCounts[kind]<0||s->world.things->thingCounts[kind]>1024)return 0;
  totalNative+=s->world.things->thingCounts[kind];
 }
 for(int x=0;x<s->world.dungeon->maps[4].width;x++)for(int y=0;y<s->world.dungeon->maps[4].height;y++){
  unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,4,x,y);
  unsigned char square=s->world.dungeon->tiles[4].squareData[x*s->world.dungeon->maps[4].height+y];
  if(!(square&DUNGEON_SQUARE_MASK_THING_LIST)){if(t!=THING_ENDOFLIST)return 0;continue;}
  if(t==THING_NONE||t==THING_ENDOFLIST)return 0;
  for(int guard=0;t!=THING_ENDOFLIST;guard++){
   int kind=THING_GET_TYPE(t),i=THING_GET_INDEX(t);unsigned short typed;
   if(t==THING_NONE||guard>=totalNative||!nativeSize[kind]||i>=s->world.things->thingCounts[kind]||
    seenNative[t&0x3fff]||!s->world.things->rawThingData[kind]||!dm1cavern_typed_next(s->world.things,t,&typed)||
    dm1cavern_owners(s,t)!=1)return 0;
   seenNative[t&0x3fff]=1;
   const unsigned char *raw=s->world.things->rawThingData[kind]+i*nativeSize[kind];
   if(dm1topaz_word(raw)!=typed||F0512_DUNGEON_GetThingNext_Compat(s->world.things,t)!=typed)return 0;
   if(kind==THING_TYPE_GROUP){
    int ai=0,active=-1,events=0;
    const struct DungeonGroup_Compat *g=&s->world.things->groups[i];
    unsigned packed=dm1topaz_word(raw+14);
    if(g->count>3||!g->health[0]||dm1topaz_word(raw+2)!=g->slot||raw[4]!=g->creatureType||
     ((packed>>5)&3)!=g->count||(packed&15)!=g->behavior||((packed>>8)&3)!=g->direction||((packed>>10)&1)!=g->doNotDiscard)return 0;
    for(int h=0;h<4;h++)if(dm1topaz_word(raw+6+h*2)!=g->health[h]||(h<=g->count&&!g->health[h]))return 0;
    for(int a=0;a<s->world.creatureAICount;a++)if(s->world.creatureAI[a].reserved0==i&&s->world.creatureAI[a].groupMapIndex==4&&s->world.creatureAI[a].groupMapX==x&&s->world.creatureAI[a].groupMapY==y){active=a;ai++;}
    if(ai!=1||active>=s->world.pc34ActiveGroupSourceCount||!s->world.pc34ActiveGroupSourceSlotValid[active]||
     s->world.creatureAI[active].creatureType!=g->creatureType||s->world.creatureAI[active].groupCells!=g->cells)return 0;
    int sourceSlot=s->world.pc34ActiveGroupSourceSlot[active];
    if(sourceSlot<0||sourceSlot>=DM1_PC34_ACTIVE_GROUP_CAPACITY||seenSourceSlot[sourceSlot]||raw[5]!=sourceSlot)return 0;
    seenSourceSlot[sourceSlot]=1;
    for(int q=0;q<dm1wt_event_rows(s);q++){
     struct TimelineEvent_Compat payload;if(!dm1wt_event_at(s,q,&payload))continue;
     const struct TimelineEvent_Compat *e=&payload;
     if(e->kind==TIMELINE_EVENT_CREATURE_REACTION&&e->aux0==i){
      if(e->mapIndex!=4||e->mapX!=x||e->mapY!=y||e->aux1!=g->creatureType||e->aux2!=37||e->aux3!=0||!(e->aux4&0x100)||e->fireAtTick!=stairT+1)return 0;
      events++;
     }
    }
    if(events!=1)return 0;groups++;
   }
   /* Continue past C04 as well: a second group or malformed trailing
    * object must not be hidden by the first native group on this square. */
   t=typed;
  }
 }
 if(groups<=0||s->world.creatureAICount!=groups)return 0;
 for(int k=0;k<retainedCount;k++)if(dm1cavern_owners(s,retained[k])!=1)return 0;
 if(dm1cavern_owners(s,0x287c)!=1||dm1cavern_owners(s,0x28fe)!=1||dm1cavern_owners(s,0x143d)!=1||dm1cavern_owners(s,0x2015)!=1||!chain_has(s,2,17,4,0x1462)||dm1cavern_owners(s,0x1462)!=1||dm1cavern_owners(s,0x144a)!=1||!chain_has(s,3,7,5,0x144a))return 0;
 if(!dm1prisoner_resident_lifetimes(s))return 0;
 fprintf(stderr,"PRISONER PASS actual map4arrival1,8W commandT%u postT%u HP%u/%u/%u nativeGroups%d retained%d Gold/Ra/Teowand/flask/StarsOwners1\n",stairT,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,groups,retainedCount);
 for(int h=0;h<3;h++)fprintf(stderr,"PRISONER FINAL hero%d HP%u/%u mana%u/%u stamina%u/%u food%d water%d cell%d dir%d wounds%u poisonCount%u\n",h,s->world.party.champions[h].hp.current,s->world.party.champions[h].hp.maximum,s->world.party.champions[h].mana.current,s->world.party.champions[h].mana.maximum,s->world.party.champions[h].stamina.current,s->world.party.champions[h].stamina.maximum,s->world.party.champions[h].food,s->world.party.champions[h].water,s->world.party.champions[h].cell,s->world.party.champions[h].direction,s->world.party.champions[h].wounds,s->world.lifecycle.champions[h].poisonEventCount);
 return 1;
}

#undef PRISONER_REQUIRE
#endif
