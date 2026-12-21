/* Native lever548/546 and translating plate547, actual Axe/C02
 * store doors, original BlueGem/Coin pickup, true pit return and Door60 exit.
 * Exact item icons are riddle prerequisites, not a claim to solve that room. */
#ifndef DM1_PC34_MAP4_TREASURE_EXIT_ROUTE_REAL_H
#define DM1_PC34_MAP4_TREASURE_EXIT_ROUTE_REAL_H
static int dm1m4_events(const M11_GameViewState *s,int kind,int x,int y,int effect,uint32_t due)
{
 int n=0;for(int q=0;q<dm1wt_event_rows(s);q++){struct TimelineEvent_Compat payload;if(!dm1wt_event_at(s,q,&payload))continue;const struct TimelineEvent_Compat *e=&payload;n+=e->kind==kind&&e->mapIndex==4&&e->mapX==x&&e->mapY==y&&(effect<0||e->aux1==effect)&&e->fireAtTick==due;}return n;
}
static int dm1m4_axe_door(M11_GameViewState *s,unsigned char *fb,int index,int xDoor,int yDoor,int standX,int standY,int direction)
{
 fprintf(stderr,"Map4 Axe trace entry door%d pose%d,%d,d%d GT%u actionDisabled%u hp%u/%u/%u\n",index,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,s->actionDisabledTicks[1],s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
 unsigned char *raw=s->world.things->rawThingData[THING_TYPE_DOOR]+index*4,expected[4];memcpy(expected,raw,4);
 M4_REQUIRE(pose(s,4,standX,standY,direction)&&chain_has(s,4,xDoor,yDoor,(unsigned short)index)&&dm1topaz_word(raw)==THING_ENDOFLIST&&dm1topaz_word(raw+2)==0x01a1&&
  !s->world.things->doors[index].button&&s->world.things->doors[index].meleeDestructible&&s->world.things->doors[index].magicDestructible&&
  (s->world.dungeon->tiles[4].squareData[xDoor*s->world.dungeon->maps[4].height+yDoor]&7)==4&&dm1g3_equip(s,fb,dm1g3_original_katana,0x141e),
  "original closed actual store door has no button and genuine melee/magic destruction flags; actual Axe replaces the stowed Katana");
 fprintf(stderr,"Map4 Axe trace admitted door%d held%04x actionhand%04x stamina%u\n",index,DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s),s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND],s->world.party.champions[1].stamina.current);
 int scheduled=0;uint32_t due=0;
 for(int attempt=0;attempt<32&&!scheduled;attempt++) {
  while(s->actionDisabledTicks[1])M4_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s),"real source action cooldown expires before another actual Axe strike");
  M4_REQUIRE(dm1gem_formation(s,fb)&&dm1iron_actor_can_reach(s),"real source formation gives IAIDO an unblocked genuine Axe action");
  fprintf(stderr,"Map4 Axe trace formation door%d attempt%d actor%d stamina%u T%u\n",index,attempt,M11_GameView_GetActingChampionOrdinal(s),s->world.party.champions[1].stamina.current,s->world.gameTick);
  int x,y,w,h;unsigned char actions[3];
  M4_REQUIRE(M11_GameView_GetV1ActionIconCellZone(1,&x,&y,&w,&h)&&dm1heal_click(s,fb,x+w/2,y+h/2)&&
   M11_GameView_GetActingChampionOrdinal(s)==2&&M11_GameView_GetActingActionIndices(s,actions),"genuine Axe action icon exposes its source G0490 menu");
  fprintf(stderr,"Map4 Axe trace menu door%d attempt%d actor%d actions%u,%u,%u T%u\n",index,attempt,M11_GameView_GetActingChampionOrdinal(s),actions[0],actions[1],actions[2],s->world.gameTick);
  int row=-1;for(int i=0;i<3;i++)if(actions[i]==DM1_ACTION_CHOP){row=i;break;}
  if(row<0)for(int i=0;i<3;i++)if(actions[i]==DM1_ACTION_SWING){row=i;break;}
  M4_REQUIRE(row>=0&&M11_GameView_GetV1ActionMenuRowZone(row,&x,&y,&w,&h),"actual available Axe CHOP or SWING is a source closed-door melee action");
  uint32_t tick=s->world.gameTick;unsigned stamina=s->world.party.champions[1].stamina.current;
  int strike=dm1heal_click(s,fb,x+w/2,y+h/2);
  fprintf(stderr,"Map4 Axe trace strike door%d attempt%d row%d action%d click%d tick%u->%u result%d disabled%u\n",index,attempt,row,actions[row],strike,tick,s->world.gameTick,s->lastTickResult.closedDoorMelee.valid,s->actionDisabledTicks[1]);
  M4_REQUIRE(strike&&s->world.gameTick==tick+1&&M11_GameView_GetActingChampionOrdinal(s)==0&&
   s->world.party.champions[1].stamina.current<stamina&&s->actionDisabledTicks[1]==5&&
   s->lastTickResult.closedDoorMelee.valid&&s->lastTickResult.closedDoorMelee.championIndex==1&&
   s->lastTickResult.closedDoorMelee.actionIndex==actions[row]&&s->lastTickResult.closedDoorMelee.doorThingIndex==index&&
   s->lastTickResult.closedDoorMelee.disabledTicks==6&&memcmp(expected,raw,4)==0,
   "actual source Axe strike completes one input phase, pays real stamina/cooldown and preserves native door data");
  due=tick+2;scheduled=dm1m4_events(s,TIMELINE_EVENT_DOOR_DESTRUCTION,xDoor,yDoor,-1,due);
  M4_REQUIRE(scheduled<=1&&(s->world.dungeon->tiles[4].squareData[xDoor*s->world.dungeon->maps[4].height+yDoor]&7)==4,"F0232 leaves the real door closed while zero or one exact native delay2 destruction remains queued");
  fprintf(stderr,"actual map4 Axe action%d commandT%u postT%u C02due%u queued%d stamina%u->%u\n",actions[row],tick,s->world.gameTick,due,scheduled,stamina,s->world.party.champions[1].stamina.current);
 }
 M4_REQUIRE(scheduled==1,"one genuinely successful source-strength Axe strike schedules F0232 C02 destruction at commandT+2");
 while(s->world.gameTick<=due)M4_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s),"actual source timeline dispatches the due original door destruction");
 M4_REQUIRE((s->world.dungeon->tiles[4].squareData[xDoor*s->world.dungeon->maps[4].height+yDoor]&7)==5&&!dm1m4_events(s,TIMELINE_EVENT_DOOR_DESTRUCTION,xDoor,yDoor,-1,due)&&memcmp(expected,raw,4)==0&&
  dm1g3_equip(s,fb,0x141e,dm1g3_original_katana),"native actual store door is genuinely destroyed while its raw record stays unchanged and ordinary UI restores the original Katana");fprintf(stderr,"Map4 Axe trace success door%d GT%u\n",index,s->world.gameTick);return 1;
}
static int dm1m4_blue_gem_route(M11_GameViewState *s,unsigned char *fb)
{
 unsigned char *door=&s->world.dungeon->tiles[4].squareData[5*s->world.dungeon->maps[4].height+22];
 M4_REQUIRE(pose(s,4,4,22,1)&&dm1topaz_word(s->world.things->rawThingData[0]+44*4+2)==0x0060&&
  ((*door&7)==4||((*door&7)==0&&dm1m4_couatl_gate_opened_after_ranged_hit)),
  "the cleared store retains its original Door44 and only a source-verified Couatl route may leave it already open");
 if((*door&7)==4)M4_REQUIRE(dm1heal_click(s,fb,167,81),"real Door44 button admits the living party after native Couatl retirement");
 for(int wait=0;wait<64&&(*door&7);wait++)M4_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"ordinary phases fully open Door44");
 M4_REQUIRE((*door&7)==0,"actual Door44 animation completed before entering the store");
 if(!dm1m4_walk(s,4,7,23,1)){fprintf(stderr,"Map4 BlueGem fail route-to-lever goal7,23 party%d,%d,d%d GT%u\n",s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);return 0;}
 if(!dm1m4_walk(s,4,8,23,0)){fprintf(stderr,"Map4 BlueGem fail route-to-lever goal8,23 party%d,%d,d%d GT%u\n",s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);return 0;}
 M4_REQUIRE(chain_has(s,4,8,22,0x8e24)&&chain_has(s,4,8,22,0x8e22)&&dm1g3_sensor(s,548,0x8e22,0x0001,0x88a0,0x0010)&&dm1g3_sensor(s,546,0xfffe,0x0001,0x90f0,0xca00),"the real lever owns both native local Multiple1 and remote pit-toggle sensors");
 unsigned char *pit=&s->world.dungeon->tiles[4].squareData[8*s->world.dungeon->maps[4].height+25];M4_REQUIRE(*pit==0x48,"the original store escape pit is genuinely open before the real lever");
 M11_GameView_Draw(s,fb,320,200);int x,y,w,h;uint32_t t=s->world.gameTick;
 M4_REQUIRE(M11_GameView_GetD1CWallOrnamentZone(s,&x,&y,&w,&h)&&dm1heal_click(s,fb,x+w/2,33+y+h/2)&&s->world.gameTick==t+1&&dm1m4_events(s,TIMELINE_EVENT_SQUARE_STATE,8,25,2,t+1)==1,"actual wall hit queues source C09 TOGGLE at commandT+1");
 M4_REQUIRE(F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,4,8,22)==0x8e22&&dm1g3_sensor(s,548,0xfffe,0x0001,0x88a0,0x0010)&&dm1g3_sensor(s,546,0x8e24,0x0001,0x90f0,0xca00)&&s->world.things->sensors[548].next==THING_ENDOFLIST&&s->world.things->sensors[546].next==0x8e24,"source local548 rotates the genuine same-cell sensor list with exact raw/typed links");
 M4_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&*pit==0x40&&dm1wt_poison(s),"the actual next source phase closes the pit before any attempted crossing");
 if(!dm1m4_walk(s,4,8,27,2)){fprintf(stderr,"Map4 BlueGem fail route-to-pressure-pad party%d,%d,d%d pit%02x GT%u\n",s->world.party.mapX,s->world.party.mapY,s->world.party.direction,*pit,s->world.gameTick);return 0;}
 M4_REQUIRE(dm1m4_plate547_entries==1&&dm1m4_plate547_last_due==dm1m4_plate547_last_command+1&&s->world.gameTick>dm1m4_plate547_last_due&&*pit==0x48,"the captured real entry producer—not the later facing-turn endpoint—owns the delayed pit reopening behind the party");
 if(!dm1m4_walk(s,4,8,28,3)){fprintf(stderr,"Map4 BlueGem fail route-to-door66 party%d,%d,d%d GT%u\n",s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);return 0;}
 if(!dm1m4_axe_door(s,fb,66,7,28,8,28,3)){fprintf(stderr,"Map4 BlueGem fail Axe-door66 party%d,%d,d%d GT%u\n",s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);return 0;}
 if(!dm1m4_walk(s,4,5,28,3)){fprintf(stderr,"Map4 BlueGem fail route-to-door67 party%d,%d,d%d GT%u\n",s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);return 0;}
 if(!dm1m4_axe_door(s,fb,67,4,28,5,28,3)){fprintf(stderr,"Map4 BlueGem fail Axe-door67 party%d,%d,d%d GT%u\n",s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);return 0;}
 if(!dm1m4_walk(s,4,3,27,0)){fprintf(stderr,"Map4 BlueGem fail route-to-bluegem party%d,%d,d%d GT%u\n",s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);return 0;}
 M4_REQUIRE(chain_has(s,4,3,27,0x6830)&&dm1cavern_owners(s,0x2830)==1&&dm1topaz_word(s->world.things->rawThingData[10]+48*4+2)==0x009a,"the genuine source BlueGem retains original payload and one floor owner");
 int gem=0;for(int pick=0;pick<2&&!gem;pick++){
  M4_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM)!=M11_GAME_INPUT_IGNORED,"ordinary F0373/F0115 selects an actual visible store item");unsigned short held=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
  M4_REQUIRE(dm1cavern_owners(s,held)==1,"picked item has exactly one genuine cursor owner");
  if((held&0x3fff)==0x2830){M4_REQUIRE(M11_GameView_GetObjectIconIndexForThing(s,held)==129,"actual JUNK26 BlueGem is the required riddle icon129");gem=1;}
  else M4_REQUIRE((held&0x3fff)==0x184c,"the only other original stack item is native armour184C");
  M4_REQUIRE(dm1gem_store(s,fb),"real backpack UI stows the exact selected native item");
 }
 M4_REQUIRE(gem&&dm1cavern_owners(s,0x2830)==1&&!chain_has(s,4,3,27,0x6830)&&dm1cavern_owners(s,0x2895)==1,"actual BlueGem and Mirror now each own one genuine carried lifetime");
 dm1m4_stats(s,"actualBlueGem");dm1m4_frontier(s);fprintf(stderr,"Map4 actual BlueGem129/Mirror134/Bow49 checkpoint GT%u; exit/coin not yet claimed\n",s->world.gameTick);return 1;
}
static int dm1m4_find_carried_icon(M11_GameViewState *s,int icon,unsigned short *out)
{
 for(int h=0;h<3;h++)for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++){
  unsigned short t=s->world.party.champions[h].inventory[slot];if(t!=THING_NONE&&M11_GameView_GetObjectIconIndexForThing(s,t)==icon){if(dm1cavern_owners(s,t)!=1)return 0;if(out)*out=t;return 1;}
 }
 return 0;
}
static int dm1m4_treasure_exit(M11_GameViewState *s,unsigned char *fb)
{
 unsigned short coin=THING_NONE;
 if(!dm1m4_find_carried_icon(s,127,&coin)){
  M4_REQUIRE(dm1m4_walk(s,4,5,27,0)&&chain_has(s,4,5,27,0x682d)&&dm1cavern_owners(s,0x282d)==1&&dm1topaz_word(s->world.things->rawThingData[10]+45*4+2)==0x0088,"a genuinely absent riddle coin uses only its authentic source store-floor replacement");
  for(int pick=0;pick<2&&coin==THING_NONE;pick++){
   M4_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM)!=M11_GAME_INPUT_IGNORED,"ordinary source pickup selects an original coin-stack item");unsigned short t=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
   M4_REQUIRE(dm1cavern_owners(s,t)==1,"the actual selected store item has exactly one cursor owner");
   if((t&0x3fff)==0x282d){M4_REQUIRE(M11_GameView_GetObjectIconIndexForThing(s,t)==127,"native JUNK8 is the exact icon127 riddle coin, never a Gold184 key");coin=t;}
   else M4_REQUIRE((t&0x3fff)==0x282b,"the only other original coin-stack item is Rabbit's Foot282B, not Mirror2895");
   M4_REQUIRE(dm1gem_store(s,fb),"real backpack input preserves the selected original item");
  }
  M4_REQUIRE(coin!=THING_NONE,"the actual finite original GoldCoin127 was picked and stowed");
 }
 fprintf(stderr,"Map4 actual carried riddleCoin127 Thing%04x owner1 before pit-return\n",coin);
 unsigned char *pit=&s->world.dungeon->tiles[4].squareData[8*s->world.dungeon->maps[4].height+25];
 M4_REQUIRE(dm1m4_plate547_entries==1&&*pit==0x48&&dm1m4_walk(s,4,8,27,0)&&dm1m4_plate547_entries==2,"ordinary return really re-enters plate547 rather than installing a closed pit");
 for(int wait=0;wait<8&&(*pit&8);wait++)M4_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"only actual next source phases dispatch the captured plate547 toggle");
 M4_REQUIRE(*pit==0x40&&dm1m4_walk(s,4,8,23,3)&&dm1m4_walk(s,4,4,22,3)&&dm1m4_walk(s,4,3,20,0),"the truly closed return pit admits the genuine store escape");
 fprintf(stderr,"Map4 TP54 preflight destination occupant%d party%d,%d,d%d GT%u\n",
  dm1m4_group(s,4,9,17),s->world.party.mapX,s->world.party.mapY,
  s->world.party.direction,s->world.gameTick);
 if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES"))
  for(int wait=0;wait<256&&!dm1m4_reachable_from(s,9,17,0,0,10,2);wait++){
   if(wait%16==0)fprintf(stderr,"Map4 normal TP54 projected return wait%d occupant%d T%u\n",
    wait,dm1m4_group(s,4,9,17),s->world.gameTick);
   M4_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),
    "native TP54 destination and onward corridor may open during bounded source phases");
  }
 M4_REQUIRE(!getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")||
  dm1m4_reachable_from(s,9,17,0,0,10,2),
  "actual TP54 destination has a current source-planned return before entry");
 M4_REQUIRE(dm1m4_portal(s,0,54,9,17),"original TP54 actual input reaches the unoccupied store escape");
 /* The actual Screamer46 may occupy the unique 13,15 bottleneck.
  * Approach through real input, then let its source AI move before replanning. */
 M4_REQUIRE(dm1m4_walk(s,4,12,15,1),"ordinary return reaches the actual bottleneck approach without crossing its C04 owner");
 for(int phase=0;phase<128&&!dm1m4_one(s,0,10,2,0);phase++){
  if(phase%16==0)dm1m4_frontier(s);
  M4_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"bounded actual phases retain live moving bottleneck owners");
 }
 M4_REQUIRE(dm1m4_walk(s,4,0,10,2)&&dm1m4_walk(s,4,0,25,1)&&dm1m4_walk(s,4,3,25,1),"fresh actual C04-aware return reaches the separate real exit button without unneeded occupied waypoints");
 unsigned char *door=&s->world.dungeon->tiles[4].squareData[4*s->world.dungeon->maps[4].height+25];
 M4_REQUIRE(chain_has(s,4,4,25,0x003c)&&s->world.things->doors[60].button&&dm1topaz_word(s->world.things->rawThingData[0]+60*4+2)==0x0043&&(*door&7)==4,"original horizontal Door60 has its actual0043 button properties");
 M4_REQUIRE(dm1heal_click(s,fb,167,81),"real C080 exit button begins source C01 animation");
 for(int wait=0;wait<64&&(*door&7);wait++)M4_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"real native door timers fully open Door60");
 M4_REQUIRE((*door&7)==0&&dm1m4_walk(s,4,5,25,1)&&dm1m4_stairs(s,5,6,20,1),"real F0705 down-stair projection and F0003 enter map5 at6,20E");
 int icons[4]={49,129,134,127};for(int k=0;k<4;k++){unsigned short t=THING_NONE;M4_REQUIRE(dm1m4_find_carried_icon(s,icons[k],&t),"every exact original riddle icon is genuinely carried across the new native map handoff");fprintf(stderr,"Map5 actual riddle icon%d Thing%04x owner1\n",icons[k],t);}
 dm1m4_stats(s,"actualMap5Arrival");dm1m4_frontier(s);fprintf(stderr,"Map4 PASS actual full required-items exit map5:6,20E GT%u; RiddleRoom puzzle not yet claimed\n",s->world.gameTick);return 1;
}

#endif
