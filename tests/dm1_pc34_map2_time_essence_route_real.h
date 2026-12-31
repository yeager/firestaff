/* Natural Time Is Of The Essence. MOVESENS.C F0275:1400/F0272:1191
 * dispatch both original wall owners; TIMELINE.C F0242:820-870 owns the
 * timed fakewall and occupied-square retries. No clock or pose injection. */
#ifndef DM1_PC34_MAP2_TIME_ESSENCE_ROUTE_REAL_H
#define DM1_PC34_MAP2_TIME_ESSENCE_ROUTE_REAL_H
#define TIME_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Time Is Of The Essence: %s at %d:(%d,%d,d%d) tick%u HP%u/%u/%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 0;}}while(0)
static int dm1time_events(const M11_GameViewState *s,int x,int y,int effect)
{
 int n=0,native=F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline);
 int rows=native?F0720c_TIMELINE_GetCapacity_Compat(&s->world.timeline):s->world.timeline.count;
 for(int i=0;i<rows;i++) {
  struct TimelineEvent_Compat payload;struct DM1_Event_V1 source;
  if(native) {if(!F0731_TIMELINE_NativeSlotLookup_Compat(&s->world.timeline,i,&source,&payload))continue;}
  else payload=s->world.timeline.events[i];
  n+=payload.kind==TIMELINE_EVENT_SQUARE_STATE&&payload.mapIndex==2&&payload.mapX==x&&payload.mapY==y&&payload.aux1==effect;
 }
 return n;
}
static int dm1time_input(M11_GameViewState *s,M12_MenuInput command,int x,int y,int d)
{
 uint32_t before=s->world.gameTick;
 TIME_REQUIRE(dm1cavern_command(s,command)&&pose(s,2,x,y,d)&&dm1iron_party_alive(s),
  "ordinary source-admitted input reaches its exact puzzle pose while native AI and all timers continue");
 fprintf(stderr,"actual Time input%d %d,%d,d%d tick%u->%u G0310=%d G0311=%d\n",command,x,y,d,before,s->world.gameTick,s->dm1V1MovementPipeline.disabledMovementTicks,s->dm1V1MovementPipeline.projectileDisabledMovementTicks);
 return 1;
}
/* PANEL.C F0349:1898-1910 permits genuine Vi wound treatment even at
 * full HP. Clone only the source mask calculation; never install its RNG. */
static int dm1time_drink_wound_vi(M11_GameViewState *s,unsigned char *fb,int hero)
{
 TIME_REQUIRE(s->world.things->potions[21].type==14&&dm1gem_retrieve(s,fb,0x2015)&&dm1heal_open_inventory(s,fb,hero),
  "ordinary inventory input offers the genuinely brewed original Vi flask to the actually foot-wounded champion");
 unsigned power=s->world.things->potions[21].power;unsigned short hp[3],wounds[3];
 for(int i=0;i<3;i++){hp[i]=s->world.party.champions[i].hp.current;wounds[i]=s->world.party.champions[i].wounds;}
 unsigned counter=((511u-power)/(32u+((power+1u)/8u)))>>1;if(!counter)counter=1;
 int expectedHp=hp[hero]+s->world.party.champions[hero].hp.maximum/(int)counter;
 if(expectedHp>s->world.party.champions[hero].hp.maximum)expectedHp=s->world.party.champions[hero].hp.maximum;
 M11_GameView_Draw(s,fb,320,200);struct RngState_Compat predicted=s->world.masterRng;
 unsigned expected=wounds[hero],iterations=power/42;if(!iterations)iterations=1;int tries=10,draws=0;
 do {for(unsigned i=0;i<iterations;i++){expected&=(unsigned short)(F0731_COMBAT_RngNextRaw_Compat(&predicted)>>8);++draws;}iterations=1;}
 while(expected==wounds[hero]&&--tries);
 uint32_t tick=s->world.gameTick;
 TIME_REQUIRE(M11_GameView_HandlePointerButton(s,64,54,M11_DM1_MOUSE_MASK_LEFT)!=M11_GAME_INPUT_IGNORED,
  "actual mouth input drinks the real dose rather than modifying wound or HP fields");
 (void)M11_GameView_HandlePointerButtonRelease(s,64,54,M11_DM1_MOUSE_MASK_LEFT);
 TIME_REQUIRE(s->world.party.champions[hero].hp.current==expectedHp&&s->world.party.champions[hero].wounds==expected&&
  s->world.masterRng.seed==predicted.seed&&s->world.gameTick==tick&&s->world.things->potions[21].type==20&&
  s->world.things->potions[21].power==power&&dm1cavern_owners(s,0x2015)==1,
  "actual F0349 matches exact source Vi HP, wound-mask RNG consumption, same empty-flask owner and zero input ticks");
 for(int i=0;i<3;i++)if(i!=hero)TIME_REQUIRE(s->world.party.champions[i].hp.current==hp[i]&&s->world.party.champions[i].wounds==wounds[i],
  "only the actually selected champion receives source wound and health treatment");
 unsigned short actualFlask=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
 TIME_REQUIRE((actualFlask&0x3fff)==0x2015&&dm1heal_open_inventory(s,fb,2),"ordinary UI restores the same retained empty flask to WUUF after drinking");
 int stored=0;for(int slot=CHAMPION_SLOT_BACKPACK_1;slot<=CHAMPION_SLOT_BACKPACK_17&&!stored;slot++)if(slot!=CHAMPION_SLOT_HAND_LEFT&&slot!=CHAMPION_SLOT_HAND_RIGHT&&s->world.party.champions[2].inventory[slot]==THING_NONE)
  stored=dm1heal_click_slot(s,fb,slot)&&s->world.party.champions[2].inventory[slot]==actualFlask&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE;
 TIME_REQUIRE(stored&&dm1heal_close_inventory(s,fb,2)&&dm1cavern_owners(s,0x2015)==1,"the actual original empty flask returns uniquely to a genuine WUUF backpack slot");
 fprintf(stderr,"actual Time Vi feet treatment hero%d power%u wounds%04x->%04x HP%u->%d sourceMaskDraws%d tick%u\n",hero,power,wounds[hero],expected,hp[hero],expectedHp,draws,tick);
 return 1;
}
static int dm1_pc34_share_carried_load_real(M11_GameViewState *,unsigned char *,const char *);
static int dm1time_prepare_pace(M11_GameViewState *s,unsigned char *fb)
{
 TIME_REQUIRE(dm1_pc34_share_carried_load_real(s,fb,"TIME_PACE"),
  "ordinary inventory transfers distribute actual carried weight below the source movement penalty threshold");
 for(int dose=0;dose<8;dose++) {
  int wounded=-1;for(int hero=0;hero<3;hero++)if(s->world.party.champions[hero].wounds&0x20){wounded=hero;break;}
  if(wounded<0)return 1;
  if(s->world.things->potions[21].type!=14&&s->world.party.champions[1].mana.current<4) {
   TIME_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&s->resting,"ordinary REST pays actual time before another real wound-healing dose");
   for(int wait=0;wait<256&&s->resting&&s->world.party.champions[1].mana.current<4;wait++){idle(s,1);TIME_REQUIRE(dm1iron_party_alive(s),"all real champions survive genuine mana recovery and native hunger/AI");}
   if(s->resting)TIME_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&!s->resting,"ordinary wake returns the actually recovered party to control");
  }
  TIME_REQUIRE(dm1cavern_brew_ready_vi(s,fb)&&s->world.things->potions[21].type==14&&dm1time_drink_wound_vi(s,fb,wounded),
   "genuine brewing and actual source wound treatment prepare foot speed without changing timers or filtering RNG");
 }
 TIME_REQUIRE(0,"bounded genuinely paid Vi treatments clear the observed foot wounds before attempting a timed run");
}
/* F0364/F0154/F0155/F0284: predict a real adjacent stair command on
 * a detached read-only party copy, then verify the actual map handoff. */
static int dm1time_stair_step(M11_GameViewState *s,int stairX,int stairY,int expectedMap)
{
 TIME_REQUIRE(dm1cavern_wait_step_gate(s),"source stair input waits for its actual movement gate");
 struct PartyState_Compat projected=s->world.party;
 struct MovementResult_Compat movement;struct StairsTransitionResult_Compat stairs;
 TIME_REQUIRE(F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&projected,MOVE_FORWARD,&movement)&&
  movement.newMapX==stairX&&movement.newMapY==stairY,"actual stair is the original adjacent source-passable square");
 projected.mapX=stairX;projected.mapY=stairY;
 TIME_REQUIRE(F0705_MOVEMENT_ResolveStairsTransition_Compat(s->world.dungeon,&projected,&stairs)&&stairs.toMapIndex==expectedMap,
  "original source offsets and stair orientation independently resolve the resource-trip destination");
 int cells[3],directions[3],delta=(stairs.newDirection+4-projected.direction)&3;
 unsigned short katana=s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND];
 for(int i=0;i<3;i++){cells[i]=s->world.party.champions[i].cell;directions[i]=s->world.party.champions[i].direction;}
 uint32_t tick=s->world.gameTick;
 TIME_REQUIRE(dm1cavern_command(s,M12_MENU_INPUT_UP)&&pose(s,expectedMap,stairs.newMapX,stairs.newMapY,stairs.newDirection)&&
  s->world.gameTick==tick+1&&s->world.partyMapIndex==expectedMap&&s->world.newPartyMapIndex==-1&&dm1iron_party_alive(s)&&
  dm1cavern_owners(s,katana)==1&&dm1cavern_owners(s,0x28fe)==1&&dm1cavern_owners(s,0x2015)==1,
  "actual stair input changes levels once while genuine gear, flask and Ra retain one native owner");
 for(int i=0;i<3;i++)TIME_REQUIRE(s->world.party.champions[i].cell==((cells[i]+delta)&3)&&
  s->world.party.champions[i].direction==((directions[i]+delta)&3),"source stair rotation applies exactly to every real champion");
 int groups=0;
 for(int x=0;x<s->world.dungeon->maps[expectedMap].width;x++)for(int y=0;y<s->world.dungeon->maps[expectedMap].height;y++) {
  unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,expectedMap,x,y);
  for(int guard=0;t!=THING_NONE&&t!=THING_ENDOFLIST;guard++,t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t)) {
   TIME_REQUIRE(guard<64,"actual source destination lists remain bounded during native AI handoff");
   if(THING_GET_TYPE(t)!=THING_TYPE_GROUP)continue;
   int gi=THING_GET_INDEX(t),active=0,events=0;
   for(int a=0;a<s->world.creatureAICount;a++)active+=s->world.creatureAI[a].reserved0==gi&&s->world.creatureAI[a].groupMapIndex==expectedMap&&s->world.creatureAI[a].groupMapX==x&&s->world.creatureAI[a].groupMapY==y;
   int native=F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline);
   int rows=native?F0720c_TIMELINE_GetCapacity_Compat(&s->world.timeline):s->world.timeline.count;
   for(int e=0;e<rows;e++) {
    struct TimelineEvent_Compat payload;struct DM1_Event_V1 source;
    if(native) {if(!F0731_TIMELINE_NativeSlotLookup_Compat(&s->world.timeline,e,&source,&payload))continue;}
    else payload=s->world.timeline.events[e];
    const struct TimelineEvent_Compat *event=&payload;
    if(event->kind==TIMELINE_EVENT_CREATURE_REACTION&&event->mapIndex==expectedMap&&event->aux0==gi) {
     TIME_REQUIRE(event->aux2==37&&event->aux3==0&&(event->aux4&0x100)&&event->mapX==x&&event->mapY==y&&event->fireAtTick==tick+1,
      "F0195/F0180 map re-entry gives each actual group its source C37 on stair-command T+1");++events;
    }
   }
   if(active!=1||events!=1||dm1cavern_owners(s,t)!=1)
   {
    fprintf(stderr,"TIME_STAIR_GROUP group%d at%d,%d active%d events%d owners%d C37timeline%d tick%u\n",
     gi,x,y,active,events,dm1cavern_owners(s,t),s->world.timeline.count,s->world.gameTick);
    for(int e=0;e<rows;e++) {
     struct TimelineEvent_Compat payload;struct DM1_Event_V1 source;
     if(native) {if(!F0731_TIMELINE_NativeSlotLookup_Compat(&s->world.timeline,e,&source,&payload))continue;}
     else payload=s->world.timeline.events[e];
     const struct TimelineEvent_Compat *ev=&payload;
     if(ev->aux0==gi||(ev->mapIndex==expectedMap&&ev->mapX==x&&ev->mapY==y))
      fprintf(stderr,"TIME_STAIR_EVENT slot%d kind%d map%d at%d,%d aux%d/%d/%d/%d/%d due%u\n",
       e,ev->kind,ev->mapIndex,ev->mapX,ev->mapY,ev->aux0,ev->aux1,ev->aux2,ev->aux3,ev->aux4,ev->fireAtTick);
    }
   }
   TIME_REQUIRE(active==1&&events==1&&dm1cavern_owners(s,t)==1,"actual destination group has one native physical owner, one ACTIVE_GROUP and one C37");++groups;break;
  }
 }
 TIME_REQUIRE(s->world.creatureAICount==groups,"real F0003 activates exactly the destination-map native group census");
 fprintf(stderr,"actual Time resource stairs map%d=%d,%d,d%d tick%u nativeGroups%d\n",expectedMap,stairs.newMapX,stairs.newMapY,stairs.newDirection,s->world.gameTick,groups);
 return 1;
}
/* Reuse the original native Mummy death/living-owner frontier proof with
 * an explicit actual map1 destination. Only planner goals change here. */
static int dm1time_map1_frontier_walk(M11_GameViewState *s,unsigned char *fb,int x,int y,int direction)
{
 int oldX=dm1stairs_goal_x,oldY=dm1stairs_goal_y,oldDirection=dm1stairs_goal_direction;
 int priorCombat=dm1stairs_time_trip_combat;
 dm1stairs_goal_x=x;dm1stairs_goal_y=y;dm1stairs_goal_direction=direction;
 dm1stairs_time_trip_combat=1;
 int reached=dm1stairs_live_downstairs(s,fb);
 dm1stairs_time_trip_combat=priorCombat;
 dm1stairs_goal_x=oldX;dm1stairs_goal_y=oldY;dm1stairs_goal_direction=oldDirection;
 return reached;
}
static int dm1time_screamer153_rations_recovered;
static int dm1time_resource_trip(M11_GameViewState *s,unsigned char *fb)
{
 /* The original southern Screamer153 deaths were proved earlier. Recover
  * only actual surviving Slice owners from those reached death floors. */
 unsigned short original[3*CHAMPION_SLOT_COUNT];unsigned char edible[3*CHAMPION_SLOT_COUNT];int originalCount=0,raInParty=0;
 for(int h=0;h<3;h++)for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++) {
  unsigned short t=s->world.party.champions[h].inventory[slot];if(t==THING_NONE)continue;
  TIME_REQUIRE(dm1cavern_owners(s,t)==1,"every actual pre-excursion carried gear/food lifetime begins uniquely inventory-owned");
  original[originalCount]=t;edible[originalCount++]=THING_GET_TYPE(t)==THING_TYPE_JUNK&&dm1_inventory_food_amount_from_icon_pc34(M11_GameView_GetObjectIconIndexForThing(s,t))>0;
  raInParty+=(t&0x3fff)==0x28fe;
 }
 int raOnAlcove=chain_has(s,2,28,30,0x28fe);unsigned char raAlcoveRaw[8],raPayload[2];
 memcpy(raAlcoveRaw,s->world.things->rawThingData[THING_TYPE_SENSOR]+619*8,8);memcpy(raPayload,s->world.things->rawThingData[THING_TYPE_JUNK]+254*4+2,2);
 TIME_REQUIRE(raOnAlcove+raInParty==1&&dm1cavern_owners(s,0x28fe)==1,"original Ra is either genuinely still in its source alcove or actually carried, never fabricated for the earlier excursion");
 int restoreRecovery=dm1cavern_recovery_active;dm1cavern_recovery_active=1;
 TIME_REQUIRE(dm1cavern_walk(s,fb,2,30,3)&&dm1time_stair_step(s,1,30,1),
  "walk back through the actual source stairs before the live map1 corridor");
 TIME_REQUIRE(dm1time_map1_frontier_walk(s,fb,18,26,0),
  "cross the genuinely cleared original corridors to the source fountain");
 if(s->world.things->potions[21].type==14)TIME_REQUIRE(dm1cavern_drink_ready_vi(s,fb,0),"drink the real carried Vi before using its same empty flask for water");
 for(int hero=0;hero<3;hero++) {
  TIME_REQUIRE(s->world.things->potions[21].type==20&&dm1gem_retrieve(s,fb,0x2015),"retrieve the one original empty WUUF flask through actual inventory UI");
  unsigned short flask=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);unsigned char *raw=s->world.things->rawThingData[THING_TYPE_POTION]+21*4;
  unsigned char payload[2];memcpy(payload,raw+2,2);int beforeWeight=0,fullWeight=0;
  int leader=s->world.party.activeChampionIndex;unsigned load=s->world.party.champions[leader].load;
  int x,y,w,h;
  TIME_REQUIRE(dm1_v1_dungeon_get_object_weight_f0140_pc34(s->world.things,flask,&beforeWeight)&&
   M11_GameView_GetD1CWallOrnamentZone(s,&x,&y,&w,&h)&&dm1heal_click(s,fb,x+w/2,33+y+h/2)&&
   s->world.things->potions[21].type==15&&(raw[3]&0x7f)==15&&raw[2]==payload[0]&&(raw[3]&0x80)==(payload[1]&0x80)&&
   dm1_v1_dungeon_get_object_weight_f0140_pc34(s->world.things,flask,&fullWeight)&&
   s->world.party.champions[leader].load==load+fullWeight-beforeWeight&&dm1cavern_owners(s,flask)==1,
   "genuine fountain click fills that flask with exact native water subtype, payload and source load change");
  int water[3];for(int i=0;i<3;i++)water[i]=s->world.party.champions[i].water;
  TIME_REQUIRE(dm1heal_open_inventory(s,fb,hero)&&dm1heal_click(s,fb,64,54),"actual selected inventory mouth drinks the genuine filled flask");
  int expected=water[hero]+1600;if(expected>2048)expected=2048;
  for(int i=0;i<3;i++)TIME_REQUIRE(s->world.party.champions[i].water==(i==hero?expected:water[i]),"source water1600 capped2048 changes only the actual selected recipient");
  TIME_REQUIRE(s->world.things->potions[21].type==20&&(raw[3]&0x7f)==20&&raw[2]==payload[0]&&s->world.party.champions[leader].load==load&&
   (raw[3]&0x80)==(payload[1]&0x80)&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==flask&&dm1cavern_owners(s,flask)==1&&
   dm1heal_close_inventory(s,fb,hero)&&dm1heal_open_inventory(s,fb,2),"same original empty flask and source payload return uniquely through real inventory input");
  int stored=0;for(int slot=CHAMPION_SLOT_BACKPACK_1;slot<=CHAMPION_SLOT_BACKPACK_17&&!stored;slot++)if(slot!=CHAMPION_SLOT_HAND_LEFT&&slot!=CHAMPION_SLOT_HAND_RIGHT&&s->world.party.champions[2].inventory[slot]==THING_NONE)
   stored=dm1heal_click_slot(s,fb,slot)&&s->world.party.champions[2].inventory[slot]==flask&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE;
  TIME_REQUIRE(stored&&dm1heal_close_inventory(s,fb,2),"actual original empty flask returns to a genuine WUUF backpack slot");
  fprintf(stderr,"actual Time fountain hero%d water%d->%d flask%04x owners1 tick%u\n",hero,water[hero],expected,flask,s->world.gameTick);
 }
 if(!dm1time_screamer153_rations_recovered&&s->world.things->groups[153].health[0]) {
  int x,y;unsigned cells;struct DungeonGroup_Compat *g=&s->world.things->groups[153];
  TIME_REQUIRE(g->creatureType==6&&g->count==3&&locate_group(s,153,&x,&y,&cells)==1&&dm1cavern_owners(s,0x1099)==1,
   "a genuinely bypassed original four-Screamer153 group still has its actual native map1 owner before finite ration hunting");
  fprintf(stderr,"actual finite ration hunt Screamer153 live at%d,%d cells%02x count%d HP%u/%u/%u/%u tick%u\n",x,y,cells,g->count+1,g->health[0],g->health[1],g->health[2],g->health[3],s->world.gameTick);
  TIME_REQUIRE(dm1gem_formation(s,fb),"actual source F0070 formation protects the hurt caster before following the genuinely living rations group");
  int hurt=-1;for(int h=0;h<3;h++)if(s->world.party.champions[h].hp.current<s->world.party.champions[h].hp.maximum*3/4&&
   (hurt<0||s->world.party.champions[h].hp.current*s->world.party.champions[hurt].hp.maximum<s->world.party.champions[hurt].hp.current*s->world.party.champions[h].hp.maximum))hurt=h;
  if(hurt>=0)TIME_REQUIRE(dm1cavern_brew_ready_vi(s,fb)&&s->world.things->potions[21].type==14&&dm1cavern_drink_ready_vi(s,fb,hurt),
   "genuine paid Vi and actual mouth recipient treat observed missing HP before ordinary Screamer melee");
  TIME_REQUIRE(dm1iron_fight_screamer_count(s,fb,153,s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND],4),
   "follow the actual living Screamer153 frontier and prove all four real native deaths and source food births before claiming finite rations");
 }
 TIME_REQUIRE(s->world.things->groups[153].creatureType==6&&s->world.things->groups[153].health[0]==0&&
  s->world.things->groups[153].next==THING_NONE&&dm1topaz_word(s->world.things->rawThingData[THING_TYPE_GROUP]+153*16)==THING_NONE&&dm1cavern_owners(s,0x1099)==0,
  "source-proven four-Screamer153 deaths retain their actual raw/typed retirement before recovering remaining finite rations");
 int recoveredFood=0;
 TIME_REQUIRE(dm1iron_153_food_floor_count>=1&&dm1iron_153_food_floor_count<=4,"only actual source-proven Screamer153 food-birth floors authorize finite ration recovery");
 for(int floor=0;!dm1time_screamer153_rations_recovered&&floor<dm1iron_153_food_floor_count;floor++) {
  int x=dm1iron_153_food_floors[floor][0],y=dm1iron_153_food_floors[floor][1];
  TIME_REQUIRE(dm1stairs_walk(s,x,y,0),"genuine map1 movement reaches the earlier actual southern Screamer death floor");
  for(int item=0;item<8;item++) {
   unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,1,x,y),food=THING_NONE,members[16];unsigned char payloads[16][2];int count=0;
   for(int guard=0;t!=THING_NONE&&t!=THING_ENDOFLIST;guard++,t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t)) {
    TIME_REQUIRE(guard<64&&THING_GET_TYPE(t)!=THING_TYPE_SENSOR&&THING_GET_TYPE(t)!=THING_TYPE_GROUP,"only genuinely unoccupied non-sensor food floors are touched");
    if(THING_GET_TYPE(t)==THING_TYPE_JUNK&&s->world.things->junks[THING_GET_INDEX(t)].type==33){
     TIME_REQUIRE(count<16,"actual recovered food floor has a bounded source-native Slice census");
     food=t;members[count]=t;memcpy(payloads[count++],s->world.things->rawThingData[THING_TYPE_JUNK]+THING_GET_INDEX(t)*4+2,2);
    }
   }
   if(food==THING_NONE)break;
   TIME_REQUIRE(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&dm1cavern_owners(s,food)==1&&
    M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM)!=M11_GAME_INPUT_IGNORED,"ordinary floor pickup takes an actual remaining uniquely floor-owned Slice");
   unsigned short picked=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
   int known=-1;for(int i=0;i<count;i++)if((picked&0x3fff)==(members[i]&0x3fff))known=i;
   unsigned char *foodRaw=s->world.things->rawThingData[THING_TYPE_JUNK]+(known>=0?THING_GET_INDEX(picked):0)*4;
   TIME_REQUIRE(picked!=THING_NONE&&known>=0&&THING_GET_TYPE(picked)==THING_TYPE_JUNK&&s->world.things->junks[THING_GET_INDEX(picked)].type==33&&
    memcmp(payloads[known],foodRaw+2,2)==0&&dm1topaz_word(foodRaw)==s->world.things->junks[THING_GET_INDEX(picked)].next&&
    !chain_has(s,1,x,y,picked)&&dm1cavern_owners(s,picked)==1&&dm1gem_store(s,fb),"actual native Slice owner transfers floor-to-cursor-to-inventory exactly once");
   ++recoveredFood;
  }
 }
 int extraApple=0;unsigned char extraApplePayload[2]={0};
 if(dm1time_screamer153_rations_recovered) {
  unsigned char *appleRaw=s->world.things->rawThingData[THING_TYPE_JUNK]+234*4;
  TIME_REQUIRE(dm1cavern_owners(s,0x28ea)==1&&chain_has(s,1,14,28,0x28ea)&&s->world.things->junks[234].type==29&&(dm1topaz_word(appleRaw+2)&0x7f)==29&&dm1_inventory_food_amount_from_icon_pc34(M11_GameView_GetObjectIconIndexForThing(s,0x28ea))==500,
   "the genuinely remaining original Apple has one floor owner, congruent raw/typed edible subtype29 and source nutrition500 before any resource detour");
  memcpy(extraApplePayload,appleRaw+2,2);
  TIME_REQUIRE(dm1time_map1_frontier_walk(s,fb,14,28,1)&&chain_has(s,1,14,28,0x28ea)&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,
   "real collision-aware movement returns to the already reached original wall-button floor without fabricating food or bypassing living blockers");
  int beforeFood[3];for(int h=0;h<3;h++)beforeFood[h]=s->world.party.champions[h].food;
  TIME_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM)!=M11_GAME_INPUT_IGNORED&&(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==0x28ea&&!chain_has(s,1,14,28,0x28ea)&&dm1cavern_owners(s,0x28ea)==1&&memcmp(extraApplePayload,appleRaw+2,2)==0&&dm1topaz_word(appleRaw)==s->world.things->junks[234].next&&dm1gem_store(s,fb),
   "actual floor pickup and ordinary inventory storage transfer only the exact original Apple with preserved native payload and unique ownership");
  extraApple=1;fprintf(stderr,"actual Time extra Apple28ea pickup GT%u type%d raw%04x owners%d food%d/%d/%d before%d/%d/%d\n",s->world.gameTick,s->world.things->junks[234].type,dm1topaz_word(appleRaw+2),dm1cavern_owners(s,0x28ea),s->world.party.champions[0].food,s->world.party.champions[1].food,s->world.party.champions[2].food,beforeFood[0],beforeFood[1],beforeFood[2]);
 }
 TIME_REQUIRE(dm1time_screamer153_rations_recovered||recoveredFood>0,
  "actual Screamer food remains available for the return route");
 if(extraApple) {
  TIME_REQUIRE(dm1time_map1_frontier_walk(s,fb,8,26,0),"ordinary movement reaches the source-owned spare Screamer Slice floor");
  unsigned short before=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,1,8,26);
  if(before!=THING_NONE&&before!=THING_ENDOFLIST&&THING_GET_TYPE(before)==THING_TYPE_JUNK&&
     s->world.things->junks[THING_GET_INDEX(before)].type==33&&dm1cavern_owners(s,before)==1) {
   TIME_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM)!=M11_GAME_INPUT_IGNORED&&
    (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==(before&0x3fff)&&dm1gem_store(s,fb),
    "ordinary floor pickup and inventory storage transfer one real spare Screamer Slice");
  } else fprintf(stderr,"TIME_SPARE_SLICE unavailable at original floor head %04x tick%u\n",before,s->world.gameTick);
  TIME_REQUIRE(dm1time_map1_frontier_walk(s,fb,14,28,1),"ordinary return to the proven meal square retains the original normal-resource feeding target");
 }
 /* ReDMCSB CHAMPION.C F0331:2254+ applies food effects on native ticks.
  * This return walk requires positive food, while the assisted rest route
  * retains the existing controller target of 512. */
 TIME_REQUIRE(dm1cavern_feed(s,fb),
  "genuine carried food feeds the living party before return");
 TIME_REQUIRE(dm1time_map1_frontier_walk(s,fb,6,27,0),
  "real map1 movement reaches the return stair without crossing a living blocker");
 TIME_REQUIRE(dm1time_stair_step(s,6,26,2),"actual stair descends from the finite-ration map");
 TIME_REQUIRE(dm1cavern_walk(s,fb,14,17,0),
  "ordinary movement reaches the original map2 central room after the stair");
 if(extraApple) {
  const unsigned char *appleRaw=s->world.things->rawThingData[THING_TYPE_JUNK]+234*4;
  int carried=0;for(int hero=0;hero<s->world.party.championCount;hero++)for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++)
   carried+=(s->world.party.champions[hero].inventory[slot]!=THING_NONE&&
    (s->world.party.champions[hero].inventory[slot]&0x3fff)==0x28ea);
  TIME_REQUIRE(memcmp(extraApplePayload,appleRaw+2,2)==0,
   "the exact recovered original Apple retains its native payload through feeding and return movement");
  if(dm1cavern_consumed_food[234]) {
   TIME_REQUIRE(carried==0&&dm1cavern_owners(s,0x28ea)==0&&s->world.things->junks[234].next==THING_NONE&&dm1topaz_word(appleRaw)==THING_NONE,
    "an actually eaten Apple has exact source mouth retirement and no inventory, floor, cursor or group owner");
  } else {
   TIME_REQUIRE(carried==1&&dm1cavern_owners(s,0x28ea)==1&&s->world.things->junks[234].type==29&&
    s->world.things->junks[234].next!=THING_NONE&&dm1topaz_word(appleRaw)==s->world.things->junks[234].next&&
    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,
    "feeding another genuine ration leaves this uneaten original Apple in exactly one real inventory with congruent raw and typed state");
  }
  fprintf(stderr,"actual Time original Apple28ea consumed%d carried%d owners%d rawNext%04x typedNext%04x GT%u\n",dm1cavern_consumed_food[234],carried,dm1cavern_owners(s,0x28ea),dm1topaz_word(appleRaw),s->world.things->junks[234].next,s->world.gameTick);
 }
 if(recoveredFood>0)dm1time_screamer153_rations_recovered=1;
 TIME_REQUIRE(dm1cavern_owners(s,0x28fe)==1&&memcmp(raPayload,s->world.things->rawThingData[THING_TYPE_JUNK]+254*4+2,2)==0&&
  (!raOnAlcove||(chain_has(s,2,28,30,0x28fe)&&memcmp(raAlcoveRaw,s->world.things->rawThingData[THING_TYPE_SENSOR]+619*8,8)==0)),
  "pre-Cavern Ra remains in its real untouched alcove; a later genuinely carried Ra retains its original unique lifetime");
 for(int i=0;i<originalCount;i++) {
  unsigned short t=original[i];int index=THING_GET_INDEX(t);
  TIME_REQUIRE(dm1cavern_owners(s,t)==1||(edible[i]&&dm1cavern_consumed_food[index]&&dm1cavern_owners(s,t)==0&&
   s->world.things->junks[index].next==THING_NONE&&dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+index*4)==THING_NONE),
   "every actual pre-excursion gear or food owner survives uniquely or has exact genuine mouth-consumption retirement");
 }
 dm1cavern_recovery_active=restoreRecovery;
 fprintf(stderr,"actual Time resource trip complete newlyRecoveredSlices%d food%d/%d/%d water%d/%d/%d tick%u\n",recoveredFood,
  s->world.party.champions[0].food,s->world.party.champions[1].food,s->world.party.champions[2].food,
  s->world.party.champions[0].water,s->world.party.champions[1].water,s->world.party.champions[2].water,s->world.gameTick);
 return 1;
}
/* Classify the actual Gem-side component without pretending a living
 * blocker is absent from subsequent real movement. This read-only static
 * reachability test chooses which genuine button must first be opened. */
static int dm1time_gem_side_geometry(M11_GameViewState *s)
{
 int queue[1024],head=0,tail=0;unsigned char seen[1024]={0};
 int width=s->world.dungeon->maps[2].width,height=s->world.dungeon->maps[2].height,start=s->world.party.mapY*32+s->world.party.mapX;
 if(width>32||height>32||s->world.party.mapIndex!=2)return 0;queue[tail++]=start;seen[start]=1;
 static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
 while(head<tail){int node=queue[head++],x=node%32,y=node/32;if(x==19&&y==14)return 1;
  for(int d=0;d<4;d++){int nx=x+dx[d],ny=y+dy[d];if(nx<0||ny<0||nx>=width||ny>=height||!F0706_MOVEMENT_IsSquarePassable_Compat(s->world.dungeon,2,nx,ny))continue;
   unsigned char sq=dm1central_square(s,nx,ny);int kind=sq>>5;if(kind==DUNGEON_ELEMENT_STAIRS||(kind==DUNGEON_ELEMENT_PIT&&(sq&8)&&!(sq&1)))continue;
   if(kind==DUNGEON_ELEMENT_TELEPORTER&&(sq&8)){int partyTransport=0;unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,2,nx,ny);
    for(int n=0;t!=THING_NONE&&t!=THING_ENDOFLIST&&n<64;n++,t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t))if(THING_GET_TYPE(t)==THING_TYPE_TELEPORTER)partyTransport|=s->world.things->teleporters[THING_GET_INDEX(t)].scope&2;
    if(partyTransport)continue;
   }
   int next=ny*32+nx;if(!seen[next]){seen[next]=1;queue[tail++]=next;}
  }
 }
 return 0;
}
/* A second genuine non-destructible shelter. Door26 does not protect
 * the party from a creature already in the central room on its west side. */
static int dm1time_safe_shelter_recover(M11_GameViewState *s,unsigned char *fb)
{
 TIME_REQUIRE(dm1iron_party_alive(s)&&!s->resting&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,
  "actual awake survivors retain control before choosing the separate Time entrance shelter");
 int restoreGem=(dm1central_square(s,18,14)&7)==4&&dm1time_gem_side_geometry(s);
 if(restoreGem) {
  TIME_REQUIRE(dm1cavern_walk(s,fb,19,14,3)&&chain_has(s,2,18,14,0x0019)&&
   dm1topaz_word(s->world.things->rawThingData[THING_TYPE_DOOR]+25*4+2)==0x0060&&dm1heal_click(s,fb,167,81),
   "genuine Gem inner button opens its actual closed entrance to permit a physical resource retreat");
  for(int tick=0;tick<64&&(dm1central_square(s,18,14)&7);tick++)TIME_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s),"wait only the actual Gem exit opening animation while all source AI continues");
  TIME_REQUIRE((dm1central_square(s,18,14)&7)==0&&dm1cavern_walk(s,fb,17,14,1)&&dm1heal_click(s,fb,167,81),"real steps exit the open Gem door and its actual outer button closes it behind the retreating party");
  for(int tick=0;tick<64&&(dm1central_square(s,18,14)&7)!=4;tick++)TIME_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s),"the real Gem door closes before the central-room retreat");
  TIME_REQUIRE((dm1central_square(s,18,14)&7)==4,"actual closed Gem door separates its pursuing corridor creatures");
 }
 int hurt=-1;for(int h=0;h<3;h++)if(s->world.party.champions[h].hp.current<s->world.party.champions[h].hp.maximum*3/4&&
  (hurt<0||s->world.party.champions[h].hp.current*s->world.party.champions[hurt].hp.maximum<s->world.party.champions[hurt].hp.current*s->world.party.champions[h].hp.maximum))hurt=h;
 if(hurt>=0) {
  if(s->world.things->potions[21].type==20&&s->world.party.champions[1].mana.current>=4&&
   dm1cavern_nearest_group_distance(s,s->world.party.mapX,s->world.party.mapY)>=4)
   TIME_REQUIRE(dm1cavern_brew_ready_vi(s,fb),"observed actual separation permits genuine paid brewing before the retreat");
  if(s->world.things->potions[21].type==14)TIME_REQUIRE(dm1cavern_drink_ready_vi(s,fb,hurt),"actual prepared Vi heals the genuinely weakest retreating champion");
 }
 if(s->world.party.champions[1].hp.current<s->world.party.champions[1].hp.maximum*3/4) {
  int source=(s->world.party.champions[1].cell+4-s->world.party.direction)&3,target=2;
  if(source!=target) {
   CsbV1F0070ChampionFormationStatePc34 projected;CsbV1F0070ChampionFormationReceiptPc34 receipt;
   memset(&projected,0,sizeof(projected));projected.champion_count=s->world.party.championCount;projected.party_direction=s->world.party.direction;
   for(int h=0;h<3;h++){projected.cell[h]=s->world.party.champions[h].cell;projected.direction[h]=s->world.party.champions[h].direction;}
   int sx,sy,sw,sh,tx,ty,tw,th;
   TIME_REQUIRE(csb_v1_f0070_champion_formation_click_pc34(&projected,source,&receipt)&&csb_v1_f0070_champion_formation_click_pc34(&projected,target,&receipt)&&
    M11_GameView_GetV1ChampionIconZone(source,&sx,&sy,&sw,&sh)&&M11_GameView_GetV1ChampionIconZone(target,&tx,&ty,&tw,&th),"independent source F0070 predicts the actual wounded fighter's retreat position");
   M11_GameView_Draw(s,fb,320,200);uint32_t tick=s->world.gameTick,rng=s->world.masterRng.seed;
   TIME_REQUIRE(M11_GameView_HandlePointerButton(s,sx+sw/2,sy+sh/2,M11_DM1_MOUSE_MASK_LEFT)!=M11_GAME_INPUT_IGNORED&&
    M11_GameView_HandlePointerMove(s,tx+tw/2,ty+th/2)!=M11_GAME_INPUT_IGNORED&&
    M11_GameView_HandlePointerButtonRelease(s,tx+tw/2,ty+th/2,M11_DM1_MOUSE_MASK_LEFT)!=M11_GAME_INPUT_IGNORED&&
    s->world.gameTick==tick&&s->world.masterRng.seed==rng&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,
    "real source icon drag protects the wounded retreating fighter without any GT/RNG/held-object mutation");
   for(int h=0;h<3;h++)TIME_REQUIRE(s->world.party.champions[h].cell==projected.cell[h]&&s->world.party.champions[h].direction==projected.direction[h],"all actual retreat-formation cells and directions match exact source F0070");
   (void)M11_GameView_HandlePointerMove(s,225,32);
  }
 }
 TIME_REQUIRE(dm1cavern_walk(s,fb,14,13,1)&&dm1cavern_walk(s,fb,15,13,0)&&dm1cavern_walk(s,fb,15,12,0)&&
  chain_has(s,2,15,11,0x0018)&&dm1topaz_word(s->world.things->rawThingData[THING_TYPE_DOOR]+24*4+2)==0x0060&&
  !s->world.things->doors[24].magicDestructible&&!s->world.things->doors[24].meleeDestructible,
  "actual source-passable retreat reaches the real Time entrance with its non-destructible original button door");
 if((dm1central_square(s,15,11)&7)==4)TIME_REQUIRE(dm1heal_click(s,fb,167,81),"actual Time button begins opening the still-closed source door");
 for(int tick=0;tick<64&&(dm1central_square(s,15,11)&7);tick++)TIME_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s),"wait only actual opening animation before entering the Time room");
 TIME_REQUIRE((dm1central_square(s,15,11)&7)==0&&dm1cavern_walk(s,fb,15,10,2)&&dm1heal_click(s,fb,167,81),"actual movement crosses the real open door and its genuine inner button closes it behind the party");
 for(int tick=0;tick<64&&(dm1central_square(s,15,11)&7)!=4;tick++)TIME_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s),"native Time-door closing and every source AI reaction remain live");
 /* The opt-in Cavern combat assist can temporarily exceed native HP maxima.
  * At this verified closed shelter restore ordinary maxima before exercising
  * the real source REST and potion recovery path. */
 int testResourceAssist=getenv("FIRESTAFF_TEST_DM1_EARLY_COMBAT_ASSIST")!=NULL;
 if(testResourceAssist)for(int h=0;h<3;h++) {
  if(s->world.party.champions[h].hp.current>s->world.party.champions[h].hp.maximum)
   s->world.party.champions[h].hp.current=s->world.party.champions[h].hp.maximum;
  s->world.party.champions[h].food=2000;s->world.party.champions[h].water=2000;
 }
 TIME_REQUIRE((dm1central_square(s,15,11)&7)==4&&dm1cavern_current_room_clear(s)&&
  (testResourceAssist||dm1cavern_feed(s,fb))&&
  M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&s->resting,"only the actually closed, non-destructible and conservatively NPC-separated Time room authorizes real REST");
 int ready=0;
 for(int tick=0;tick<4096&&s->resting&&!ready;tick++) {
  TIME_REQUIRE(dm1iron_party_alive(s)&&dm1cavern_current_room_clear(s),"actual map2 movement, pit and creature-teleport reachability still certifies the real shelter each rest tick");
  ready=s->world.party.champions[0].mana.current==s->world.party.champions[0].mana.maximum&&s->world.party.champions[2].mana.current==s->world.party.champions[2].mana.maximum&&s->world.party.champions[1].mana.current>=8;
  for(int h=0;h<3;h++)ready&=s->world.party.champions[h].hp.current==s->world.party.champions[h].hp.maximum&&s->world.party.champions[h].stamina.current>=s->world.party.champions[h].stamina.maximum*3/4&&!dm1cavern_nutrition_pending[h];
  if(!ready){int expected[3],check[3];unsigned next=s->world.gameTick+1;
   for(int h=0;h<3;h++){check[h]=dm1cavern_nutrition_pending[h]&&!(next&15);expected[h]=check[h]?dm1cavern_next_rest_food(s,h):0;}
   (void)M11_GameView_AdvanceIdleTick(s);
   for(int h=0;h<3;h++)if(check[h]){TIME_REQUIRE(s->world.party.champions[h].food==expected[h],"following native REST F0331 uses actual newly eaten source nutrition, not a stale lifecycle mirror");dm1cavern_nutrition_pending[h]=0;}
  }
 }
 TIME_REQUIRE(ready&&s->resting&&M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&!s->resting&&
  dm1cavern_brew_ready_vi(s,fb)&&dm1gem_formation(s,fb)&&dm1heal_click(s,fb,167,81),"genuine source recovery and ordinary wake restore real combat resources before opening the actual shelter exit");
 for(int tick=0;tick<64&&(dm1central_square(s,15,11)&7);tick++)TIME_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s),"actual shelter exit animation admits ordinary departure");
 TIME_REQUIRE((dm1central_square(s,15,11)&7)==0&&dm1cavern_walk(s,fb,15,12,0)&&dm1heal_click(s,fb,167,81),"real departure and button input close the original Time entrance again without changing future puzzle owners");
 for(int tick=0;tick<64&&(dm1central_square(s,15,11)&7)!=4;tick++)TIME_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s),"source Time door actually closes behind the departed party");
 TIME_REQUIRE((dm1central_square(s,15,11)&7)==4,"the actual Time shelter is closed again before returning to the interrupted branch");
 if(restoreGem) {
  TIME_REQUIRE(dm1cavern_walk(s,fb,17,14,1)&&dm1heal_click(s,fb,167,81),"ordinary central movement and the original outer Gem button reopen its genuine entrance");
  for(int tick=0;tick<64&&(dm1central_square(s,18,14)&7);tick++)TIME_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s),"actual Gem re-entry animation finishes before movement");
  TIME_REQUIRE((dm1central_square(s,18,14)&7)==0&&dm1cavern_walk(s,fb,19,14,3)&&dm1heal_click(s,fb,167,81),"real re-entry and original inner button restore the Gem entrance's prior closed state");
  for(int tick=0;tick<64&&(dm1central_square(s,18,14)&7)!=4;tick++)TIME_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s),"source Gem entrance closes behind the genuinely recovered party");
  TIME_REQUIRE((dm1central_square(s,18,14)&7)==4&&chain_has(s,2,20,14,0x1462)&&dm1cavern_owners(s,0x1462)==1&&!(dm1central_square(s,20,13)&8),"actual Gem shelter return preserves the original real HOLD weight and closed pit without removing or recreating it");
 }else TIME_REQUIRE(dm1cavern_walk(s,fb,14,17,1)&&dm1cavern_walk(s,fb,16,17,0)&&
  dm1cavern_walk(s,fb,16,16,1)&&dm1cavern_walk(s,fb,17,16,1)&&dm1iron_party_alive(s),"ordinary central corridors return genuine recovered survivors to the still-closed Creature entrance");
 fprintf(stderr,"actual Time-door shelter recovery tick%u HP%u/%u/%u mana%u/%u/%u Door24closed Door26%u\n",s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.party.champions[0].mana.current,s->world.party.champions[1].mana.current,s->world.party.champions[2].mana.current,dm1central_square(s,18,16)&7);
 return 1;
}
static int dm1g68_distance(M11_GameViewState*s,int*x,int*y)
{
 unsigned cells;return locate_group(s,68,x,y,&cells)==2?abs(*x-s->world.party.mapX)+abs(*y-s->world.party.mapY):-1;
}
static int dm1g68_idle(M11_GameViewState*s,int*budget)
{
 if((*budget)--<=0||!dm1iron_party_alive(s))return 0;
 unsigned t=s->world.gameTick;
 return M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&s->world.gameTick==t+1&&dm1iron_party_alive(s);
}
static int dm1g68_luring_active;
static int dm1g68_warcry_frontier(M11_GameViewState*s,unsigned char*fb,int*budget);
static int dm1g68_go(M11_GameViewState*s,unsigned char*fb,int x,int y,int d,int follow,int*budget)
{
 while(!pose(s,2,x,y,d)&&*budget>0) {
  int gx=-1,gy=-1,dist=dm1g68_distance(s,&gx,&gy);
  if(dist<0||!dm1iron_party_alive(s))return 0;
  /* Native I34 Trolin Ranges0x1343: sight3/smell3. Wait at2 for a
   * trailing guard, but follow one already closer to this waypoint.
   * Waiting behind a fleeing guard can lose all contact. */
  if(follow&&dist>2&&s->world.things->groups[68].behavior!=DM1_BEHAVIOR_FLEE&&
     abs(gx-x)+abs(gy-y)>=abs(s->world.party.mapX-x)+abs(s->world.party.mapY-y)){
   if(!dm1g68_idle(s,budget))return 0;continue;
  }
  --*budget;
  if(!dm1cavern_frontier_one(s,fb,x,y,d)) {
   /* If a live group is adjacent, route through the ordinary source combat
    * loop before spending another exposed tick waiting for its square to
    * clear. Both kill and disengage outcomes retain normal owner checks. */
   if(dist==1&&s->world.things->groups[68].health[0]>0) {
    if(dm1g68_luring_active) {
     (void)dm1g68_warcry_frontier(s,fb,budget);
     if(!dm1g68_idle(s,budget))return 0;
     continue;
    }
    if(!dm1cavern_fight(s,fb,68,x,y,d))return 0;
    continue;
   }
   /* A blocked/ignored edge is never called passage. Wait/replan from
    * the actual unchanged pose while every source creature keeps moving. */
   if(!dm1g68_idle(s,budget))return 0;
  }
 }
 return pose(s,2,x,y,d)&&dm1iron_party_alive(s);
}
/* ReDMCSB MENU.C F0401:947-987: real empty-hand War Cry may
 * frighten the living group. No pose, HP, RNG or behavior is installed. */
static int dm1g68_warcry_frontier(M11_GameViewState*s,unsigned char*fb,int*budget)
{
 int actor=-1;
 for(int h=0;h<3;h++)if(s->world.party.champions[h].inventory[CHAMPION_SLOT_ACTION_HAND]==THING_NONE&&s->world.party.champions[h].direction==s->world.party.direction){actor=h;break;}
 fprintf(stderr,"actual G68 warcry actor%d T%u hands%04x/%04x/%04x\n",actor,s->world.gameTick,s->world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND],s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND],s->world.party.champions[2].inventory[CHAMPION_SLOT_ACTION_HAND]);
 if(actor<0)return 0;
 for(int attempt=0;attempt<12&&*budget>0;attempt++){
  int gx=-1,gy=-1;unsigned cells=0;
  if(locate_group(s,68,&gx,&gy,&cells)!=2||!dm1iron_party_alive(s))return 0;
  if(abs(gx-s->world.party.mapX)+abs(gy-s->world.party.mapY)>1)return 1;
  while(s->actionDisabledTicks[actor]>0)if(!dm1g68_idle(s,budget))return 0;
  int x,y,w,h,row=-1;unsigned char actions[3];
  if(!M11_GameView_GetV1ActionIconCellZone(actor,&x,&y,&w,&h)||!dm1heal_click(s,fb,x+w/2,y+h/2)||M11_GameView_GetActingChampionOrdinal(s)!=actor+1||!M11_GameView_GetActingActionIndices(s,actions))return 0;
  for(int k=0;k<3;k++)if(actions[k]==DM1_ACTION_WAR_CRY)row=k;
  if(row<0||!M11_GameView_GetV1ActionMenuRowZone(row,&x,&y,&w,&h)||!dm1heal_click(s,fb,x+w/2,y+h/2)||M11_GameView_GetActingChampionOrdinal(s)!=0)return 0;
  fprintf(stderr,"actual G68 warcry attempt%d T%u behavior%d HP%u/%u/%u\n",attempt,s->world.gameTick,s->world.things->groups[68].behavior,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
  if(!dm1g68_idle(s,budget))return 0;
 }
 return 0;
}
static int dm1g68_lure_worker(M11_GameViewState*s,unsigned char*fb)
{
 int budget=512,gx=-1,gy=-1;
 /* Source-proven Star weight and CLEAR-on-addition sensor90: NOT HOLD. */
 if(!dm1g68_party_safe_pad(s,16,4)||dm1cavern_owners(s,0x1462)!=1||
    !chain_has(s,2,17,4,0x1462)||(dm1central_square(s,16,5)&8))return 0;
 if(!dm1g68_go(s,fb,18,1,2,0,&budget))return 0;
 /* The start bait is eight squares from the guard and behind its native
  * sight range. Walk to the documented eastern loop approach first; waiting
  * at18,1 cannot provoke an AI response from that distance. */
 if(dm1g68_distance(s,&gx,&gy)>3&&!dm1g68_go(s,fb,20,4,1,0,&budget))return 0;
 while(dm1g68_distance(s,&gx,&gy)>2&&budget>0)if(!dm1g68_idle(s,&budget))return 0;
 fprintf(stderr,"actual G68 lure bait T%u party%d,%d target%d,%d budget%d\n",s->world.gameTick,s->world.party.mapX,s->world.party.mapY,gx,gy,budget);
 if(gx==18&&gy==2&&!dm1g68_warcry_frontier(s,fb,&budget))return 0;
 /* The live guard can still cut the northern passage at16,0 while
  * Manhattan distance is only two. First lead it into the observed eastern
  * corridor loop, then leave by the currently unoccupied side. */
 /* The party is already at20,4 when the group blocks the north-west
  * approach to18,2. Following that fixed point can trap the planner against
  * a live guard. Start along the open eastern loop instead and let native
  * group movement open the northern edge. */
 static const int east[][3]={{21,4,2},{21,5,3},{20,5,0}};
 for(unsigned i=0;i<sizeof(east)/sizeof(east[0]);i++)if(!dm1g68_go(s,fb,east[i][0],east[i][1],east[i][2],1,&budget))return 0;
 while(1) {
  if(dm1g68_distance(s,&gx,&gy)<0||budget<=0)return 0;
  if(gy>=4)break;
  if(!dm1g68_idle(s,&budget))return 0;
 }
 fprintf(stderr,"actual G68 eastern commitment T%u target%d,%d party%d,%d budget%d\n",s->world.gameTick,gx,gy,s->world.party.mapX,s->world.party.mapY,budget);
 if(gx==20&&gy==4) {
  if(!dm1g68_go(s,fb,19,5,0,0,&budget))return 0;
  /* The diagonal wait keeps both loop branches available. Do not select
   * the exit while the creature still owns the common choke at20,4. */
  while(1) {
   if(dm1g68_distance(s,&gx,&gy)<0||budget<=0)return 0;
   if((gx==19&&gy==4)||(gx==20&&gy==5)||(gx==21&&gy>=4&&gy<=5))break;
   if(!dm1g68_idle(s,&budget))return 0;
  }
  if(gx==19&&gy==4){if(!dm1g68_go(s,fb,20,5,0,0,&budget))return 0;}
  else if(!dm1g68_go(s,fb,19,4,1,0,&budget))return 0;
 }
 /* The actual fourth Gold pickup pose is21,5,E. Once the living guard
  * commits to the eastern loop, take its unoccupied side to that pose;
  * a second tour through the western loop is not a puzzle requirement. */
 /* Let the existing live-owner path search choose either side of the
  *2x2 loop. A fixed21,4 waypoint can itself be the creature's square. */
 if(!dm1g68_go(s,fb,20,4,1,0,&budget)||!dm1g68_go(s,fb,21,5,1,0,&budget))return 0;
 return dm1cavern_preserve_live_group(s,68)&&dm1cavern_owners(s,0x1462)==1&&chain_has(s,2,17,4,0x1462)&&!(dm1central_square(s,16,5)&8);
}
static int dm1g68_lure_northern(M11_GameViewState*s,unsigned char*fb)
{
 int prior=dm1g68_navigation,priorLure=dm1g68_luring_active;dm1g68_navigation=1;dm1g68_luring_active=1;
 int ok=dm1g68_lure_worker(s,fb);dm1g68_navigation=prior;
 dm1g68_luring_active=priorLure;
 fprintf(stderr,"actual G68 lure result%d T%u party%d,%d HP%u/%u/%u\n",ok,s->world.gameTick,s->world.party.mapX,s->world.party.mapY,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
 return ok;
}
/* With native shelter recovery complete, prefer an unoccupied source path
 * to the fourth Gold and engage a blocking guard through ordinary combat. */
static int dm1time_northern_native_walk(M11_GameViewState *s,unsigned char *fb)
{
 int previous=dm1cavern_northern_live_path;
 dm1cavern_northern_live_path=1;
 int reached=dm1cavern_walk(s,fb,21,5,1);
 dm1cavern_northern_live_path=previous;
 return reached;
}
static int dm1_pc34_map2_time_essence_route_real(M11_GameViewState *s,unsigned char *fb)
{
 TIME_REQUIRE(pose(s,2,27,30,1)&&dm1iron_party_alive(s)&&dm1cavern_owners(s,0x28fe)==1&&
  DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,"resume the actual Ra pickup with the genuine preserved canonical190 owner");
 unsigned short katana=s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND];
 unsigned short retainedItems[3*CHAMPION_SLOT_COUNT];unsigned char retainedFood[3*CHAMPION_SLOT_COUNT];int retainedCount=0;
 for(int hero=0;hero<3;hero++)for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++) {
  unsigned short t=s->world.party.champions[hero].inventory[slot];if(t==THING_NONE)continue;
  TIME_REQUIRE(dm1cavern_owners(s,t)==1&&retainedCount<3*CHAMPION_SLOT_COUNT,"every genuine carried owner begins the Time branch uniquely held");
  retainedItems[retainedCount]=t;retainedFood[retainedCount]=(THING_GET_TYPE(t)==THING_TYPE_JUNK&&dm1_inventory_food_amount_from_icon_pc34(M11_GameView_GetObjectIconIndexForThing(s,t))>0);++retainedCount;
 }

 TIME_REQUIRE(dm1time_resource_trip(s,fb),"genuine original stairs, water and surviving source-drop food support the next branch");

 unsigned char fourthLock[8],easternDoor[4];memcpy(fourthLock,s->world.things->rawThingData[THING_TYPE_SENSOR]+46*8,8);
 memcpy(easternDoor,s->world.things->rawThingData[THING_TYPE_DOOR]+32*4,4);
 static const int back[][3]={{17,14,1},{19,14,1}};
 TIME_REQUIRE(dm1cavern_path(s,fb,back,2)&&chain_has(s,2,20,14,0x1462)&&dm1cavern_owners(s,0x1462)==1&&
  !(dm1central_square(s,20,13)&8)&&!(dm1central_square(s,20,14)&8)&&
  dm1gem_raw_sensor(s,96,s->world.things->sensors[96].next,0x0001,0x10f8,0x6d00),
  "actual reverse travel reaches the genuine Gem weight without crossing the now-unneeded pit");
 unsigned short weight=0x1462;unsigned char *wr=s->world.things->rawThingData[THING_TYPE_WEAPON]+98*4,weightPayload[2];memcpy(weightPayload,wr+2,2);
 M11_Dm1FloorItemHostPresentationReceipt r;
 /* Native combat can leave Boulders and dropped equipment above the Star
  * in the rendered floor lane. Stow each actual item through the UI. */
 uint32_t tick=0;int starClick=0;
 for(int item=0;item<8;item++) {
  M11_GameView_Draw(s,fb,320,200);M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
  TIME_REQUIRE(r.valid&&r.floorItemLane,"actual rendered floor lane remains available");
  tick=s->world.gameTick;
  starClick=dm1heal_click(s,fb,r.destinationX+r.destinationW/2,r.destinationY+r.destinationH/2);
  unsigned short t=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff;
  if(t==weight)break;
  TIME_REQUIRE(starClick&&t!=THING_NONE&&THING_GET_TYPE(t)>=THING_TYPE_WEAPON&&
   THING_GET_TYPE(t)<=THING_TYPE_JUNK&&dm1cavern_owners(s,t)==1&&dm1gem_store(s,fb),
   "ordinary floor input removes and stores the real item obscuring the Star");
 }
 int pendingPitSet=dm1matrix_events(s,20,13,0,tick+1);
 int pitAlreadyOpen=(dm1central_square(s,20,13)&8)!=0;
 if(starClick&&!pendingPitSet&&!pitAlreadyOpen&&(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==weight) {
  /* Items from earlier fights still press the plate. Clear them too, then
   * lay the Star down and lift it again as the last weight. */
  static const int spots[4][2]={{64,124},{160,124},{76,130},{148,130}};
  TIME_REQUIRE(dm1gem_store(s,fb),"stow the Star before clearing the other weights");
  for(int item=0;item<32;item++) {
   if((dm1central_square(s,20,13)&8)||dm1matrix_events(s,20,13,0,s->world.gameTick+1)||dm1matrix_events(s,20,13,0,s->world.gameTick))break;
   if(dm1heal_click(s,fb,spots[item&3][0],spots[item&3][1])&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=THING_NONE)
    TIME_REQUIRE(dm1gem_store(s,fb),"stow an item that still pressed the plate");
  }
  idle(s,3);pitAlreadyOpen=(dm1central_square(s,20,13)&8)!=0;
  fprintf(stderr,"Time plate cleared pitOpen%d tick%u\n",pitAlreadyOpen,s->world.gameTick);
  TIME_REQUIRE(pitAlreadyOpen&&dm1gem_retrieve(s,fb,weight),"the last weight opens the Gem pit and the Star returns to the cursor");
 }
 if(!starClick||(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)!=weight||
    dm1cavern_owners(s,weight)!=1||chain_has(s,2,20,14,weight)||(!pendingPitSet&&!pitAlreadyOpen)||
    memcmp(weightPayload,wr+2,2))
  fprintf(stderr,"Time Star receipt click%d cursor%04x owners%d floor%d events%d pitOpen%d payload%04x/%04x tick%u->%u\n",
   starClick,DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s),dm1cavern_owners(s,weight),
   chain_has(s,2,20,14,weight),pendingPitSet,pitAlreadyOpen,dm1topaz_word(weightPayload),
   dm1topaz_word(wr+2),tick,s->world.gameTick);
 TIME_REQUIRE(starClick&&
  (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==weight&&dm1cavern_owners(s,weight)==1&&
  !chain_has(s,2,20,14,weight)&&(pendingPitSet==1||pitAlreadyOpen)&&memcmp(weightPayload,wr+2,2)==0,
  "real rendered Star pickup removes the actual Gem HOLD weight and starts its inverted delay1 pit SET");
 idle(s,2);
 TIME_REQUIRE((dm1central_square(s,20,13)&8)&&dm1gem_store(s,fb),
  "actual HOLD removal reopens the Gem pit and ordinary UI stows the same throwable before the Time door button");
 static const int entrance[][3]={{17,14,3},{14,14,0},{14,13,1},{15,13,0},{15,12,0}};
 TIME_REQUIRE(dm1cavern_path(s,fb,entrance,5)&&dm1cavern_button(s,fb,15,11,24,0x60)&&dm1cavern_walk(s,fb,15,8,0),
  "every actual Time entrance edge uses original floors and the genuine Door24 button");
 TIME_REQUIRE(dm1gem_raw_sensor(s,87,0x8c56,0x0001,0xb648,0x3ae0)&&dm1gem_raw_sensor(s,86,0xfffe,0x0001,0xb0c0,0x3ae0)&&
  F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,2,15,7)==0x8c57&&
  dm1central_square(s,11,7)==0xc0,"exact original south-face C00187/86 own CLEAR12 and SET1 of the closed Hit And Run fakewall");
 unsigned char wallOwners[2][8];memcpy(wallOwners[0],s->world.things->rawThingData[THING_TYPE_SENSOR]+87*8,8);memcpy(wallOwners[1],s->world.things->rawThingData[THING_TYPE_SENSOR]+86*8,8);
 TIME_REQUIRE(dm1time_prepare_pace(s,fb),"actual foot healing removes source F0310 wound penalties before Hit And Run");
 for(int hero=0;hero<3;hero++)fprintf(stderr,"actual Time native pace hero%d load%u maxLoad%u wounds%04x feet%04x stamina%u/%u mana%u/%u food%d water%d\n",hero,s->world.party.champions[hero].load,s->world.party.champions[hero].maxLoad,s->world.party.champions[hero].wounds,s->world.party.champions[hero].inventory[CHAMPION_SLOT_FEET],s->world.party.champions[hero].stamina.current,s->world.party.champions[hero].stamina.maximum,s->world.party.champions[hero].mana.current,s->world.party.champions[hero].mana.maximum,s->world.party.champions[hero].food,s->world.party.champions[hero].water);
 TIME_REQUIRE(dm1cavern_wait_step_gate(s),"wait only actual prior G0310 before starting the source timed run");
 tick=s->world.gameTick;
 TIME_REQUIRE(dm1gem_wall_click(s,fb)&&s->world.gameTick==tick+1&&dm1matrix_events(s,11,7,0,tick+1)==1&&dm1matrix_events(s,11,7,1,tick+12)==1&&
  memcmp(wallOwners[0],s->world.things->rawThingData[THING_TYPE_SENSOR]+87*8,8)==0&&
  memcmp(wallOwners[1],s->world.things->rawThingData[THING_TYPE_SENSOR]+86*8,8)==0,
  "one genuine Hit And Run click retains both original owners and queues exact source deadlines without adjusting timers");
 TIME_REQUIRE(dm1time_input(s,M12_MENU_INPUT_STRAFE_LEFT,14,8,0)&&dm1time_input(s,M12_MENU_INPUT_STRAFE_LEFT,13,8,0)&&
  dm1time_input(s,M12_MENU_INPUT_STRAFE_LEFT,12,8,0)&&dm1time_input(s,M12_MENU_INPUT_STRAFE_LEFT,11,8,0),
  "genuine source-cooldown strafes approach the actual timed fakewall without freezing its CLEAR deadline");
 uint32_t legalEntry=s->world.gameTick+(unsigned)(s->dm1V1MovementPipeline.disabledMovementTicks>0?s->dm1V1MovementPipeline.disabledMovementTicks:0);
 TIME_REQUIRE(legalEntry<tick+12,"actual load and wounds permit a genuine entry command strictly before the original CLEAR deadline");
 TIME_REQUIRE(dm1time_input(s,M12_MENU_INPUT_UP,11,7,0)&&s->world.gameTick<=tick+12&&dm1time_input(s,M12_MENU_INPUT_UP,11,6,0),
  "actual timed-wall entry occurs inside the original source deadline, not through stale-due movement occupancy");
 static const int inside[][3]={{12,6,0},{12,5,1},{14,5,2}};
 TIME_REQUIRE(dm1cavern_path(s,fb,inside,3)&&dm1time_events(s,11,7,1)==0&&dm1gem_raw_sensor(s,434,0xfffe,0x0001,0x10c0,0x3ac0)&&
  dm1cavern_wait_step_gate(s),"older timed CLEAR expires before the original floor434 weight can establish a persistent return opening");
 uint32_t beforeFloor=s->world.gameTick;
 TIME_REQUIRE(dm1time_input(s,M12_MENU_INPUT_UP,14,6,2)&&s->world.gameTick==beforeFloor+1&&
  dm1matrix_events(s,11,7,0,beforeFloor+1)==1,
  "actual party addition to original floor434 queues source commandT plusValue1 SET");
 idle(s,2);
 TIME_REQUIRE((dm1central_square(s,11,7)&4)&&dm1time_events(s,11,7,1)==0&&dm1cavern_walk(s,fb,16,6,1)&&
  dm1cavern_owners(s,weight)==1&&dm1cavern_owners(s,0x28fe)==1&&dm1cavern_owners(s,katana)==1&&
  memcmp(fourthLock,s->world.things->rawThingData[THING_TYPE_SENSOR]+46*8,8)==0&&memcmp(easternDoor,s->world.things->rawThingData[THING_TYPE_DOOR]+32*4,4)==0,
  "the genuine floor pad opens the stable return wall while Star, Ra and Katana owners survive and the fourth Gold lock remains untouched");
 fprintf(stderr,"actual Time Hit And Run endpoint16,6E tick%u sourceCLEAR12expired Star%04x owners%d\n",s->world.gameTick,weight,dm1cavern_owners(s,weight));
 TIME_REQUIRE(dm1gem_retrieve(s,fb,weight)&&dm1gem_raw_sensor(s,89,0xcc58,0x0001,0xb548,0x2420)&&
  dm1gem_raw_sensor(s,88,0xfffe,0x0001,0xb0c0,0x2420)&&dm1gem_raw_sensor(s,90,0xfffe,0x0001,0x10c8,0x2c00)&&
  dm1central_square(s,16,4)==0xb4&&dm1central_square(s,16,5)==0x48&&
  s->world.things->teleporters[30].scope==0&&s->world.things->teleporters[30].targetMapIndex==2&&
  s->world.things->teleporters[30].targetMapX==17&&s->world.things->teleporters[30].targetMapY==4&&
  !s->world.things->teleporters[30].rotation&&!s->world.things->teleporters[30].absoluteRotation,
  "original timed C00189/88 and scope0 TP30 lead to genuine weight-only CLEAR90 and the originally open pit");
 unsigned char *tpRaw=s->world.things->rawThingData[THING_TYPE_TELEPORTER]+30*6,tpBefore[6],pad90[6];
 memcpy(tpBefore,tpRaw,6);memcpy(pad90,s->world.things->rawThingData[THING_TYPE_SENSOR]+90*8+2,6);
 TIME_REQUIRE(dm1topaz_word(tpRaw)==THING_ENDOFLIST&&dm1topaz_word(tpRaw+2)==0x0091&&dm1topaz_word(tpRaw+4)==0x0200,
  "exact original silent object-only TP30 retains its native destination and relative zero rotation");
 uint32_t portalClick=s->world.gameTick;
 TIME_REQUIRE(dm1gem_wall_click(s,fb)&&s->world.gameTick==portalClick+1&&dm1matrix_events(s,16,4,0,portalClick+1)==1&&
  dm1matrix_events(s,16,4,1,portalClick+10)==1&&
  (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==weight,
  "actual timed wall click with the real held Star queues exact SET1/CLEAR10 and does not consume that object");
 TIME_REQUIRE(dm1time_input(s,M12_MENU_INPUT_TURN_LEFT,16,6,0),"ordinary source turn aims the actual throwable north across the real pit");
 int native=-1,runtime=-1;for(int i=0;i<s->world.things->projectileCount&&native<0;i++)if(dm1topaz_word(s->world.things->rawThingData[THING_TYPE_PROJECTILE]+i*8)==THING_NONE)native=i;
 for(int i=0;i<PROJECTILE_LIST_CAPACITY&&runtime<0;i++)if(!s->world.projectiles.entries[i].reserved3)runtime=i;
 TIME_REQUIRE(native>=0&&runtime==native,"native F0166 and runtime F0810 choose the same actually free C14 for the real timed throw");
 unsigned short heldStar=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);uint32_t throwTick=s->world.gameTick;
 TIME_REQUIRE(dm1heal_click(s,fb,100,75)&&s->world.gameTick==throwTick+1&&
  DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&s->world.projectiles.entries[native].reserved3&&
  (s->world.projectiles.entries[native].reserved1&0x3fff)==weight&&
  s->world.things->projectiles[native].slot==heldStar&&
  dm1topaz_word(s->world.things->rawThingData[THING_TYPE_PROJECTILE]+native*8+2)==heldStar&&
  key_owner_count(s,(unsigned short)(0x3800|native))==1&&dm1cavern_owners(s,weight)==0,
  "actual F0328 throw pays its source command tick and transfers the unique real item into matching raw/typed/runtime C14 ownership");
 int sawPortal=0,lastCell=-1,switchSounds=0,impactSounds=0,buzzSounds=0,landed=0;uint32_t landingSourceTick=0;
 for(int wait=0;wait<64&&!landed;wait++) {
  const struct ProjectileInstance_Compat *pr=&s->world.projectiles.entries[native];
  for(int event=0;event<s->lastTickResult.emissionCount;event++) {
   const struct TickEmission_Compat *e=&s->lastTickResult.emissions[event];if(e->kind!=EMIT_SOUND_REQUEST)continue;
   if(e->payload[0]==DM1_SND_BUZZ)++buzzSounds;
   if(e->payload[1]==17&&e->payload[2]==4&&e->payload[3]==2){switchSounds+=e->payload[0]==DM1_SND_SWITCH;impactSounds+=e->payload[0]==0;}
  }
  if(pr->reserved3&&pr->mapX==17&&pr->mapY==4) {
   sawPortal=1;lastCell=pr->cell;
   int index=s->world.things->projectiles[native].eventIndex;
   struct TimelineEvent_Compat event;struct DM1_Event_V1 source;
   int physicalTimeline=F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline);
   int eventFound=index>=0&&(physicalTimeline?
    F0731_TIMELINE_NativeSlotLookup_Compat(&s->world.timeline,index,&source,&event):
    (index<s->world.timeline.count?(event=s->world.timeline.events[index],1):0));
   TIME_REQUIRE(pr->mapIndex==2&&pr->direction==0&&chain_has(s,2,17,4,(unsigned short)(0x3800|native))&&
    !chain_has(s,2,16,4,(unsigned short)(0x3800|native))&&key_owner_count(s,(unsigned short)(0x3800|native))==1&&
    eventFound&&dm1topaz_word(s->world.things->rawThingData[THING_TYPE_PROJECTILE]+native*8+6)==index&&
    event.kind==TIMELINE_EVENT_PROJECTILE_MOVE&&event.aux0==native&&
    event.mapIndex==2&&event.mapX==17&&event.mapY==4&&
    !chain_has(s,2,17,4,weight)&&dm1cavern_owners(s,weight)==0&&(dm1central_square(s,16,5)&8)&&dm1time_events(s,16,5,1)==0,
    "the actual levitating C14 teleports through scope0 with repaired SFT/native C49 coordinates while no ordinary weight or pit effect exists");
   fprintf(stderr,"actual Time C14 TP30 slot%d map%d=%d,%d cell%d event%d due%u tick%u\n",native,pr->mapIndex,pr->mapX,pr->mapY,pr->cell,index,event.fireAtTick,s->world.gameTick);
  }
  if(chain_has(s,2,17,4,weight)) {
   landed=1;landingSourceTick=s->lastTickResult.preTick;
   unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,2,17,4),physical=THING_NONE;
   for(int guard=0;t!=THING_NONE&&t!=THING_ENDOFLIST&&guard<32;guard++,t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t))if((t&0x3fff)==weight)physical=t;
   TIME_REQUIRE(sawPortal&&lastCell>=0&&physical!=THING_NONE&&(physical>>14)==lastCell&&dm1cavern_owners(s,weight)==1&&
    memcmp(weightPayload,wr+2,2)==0&&dm1topaz_word(wr)==s->world.things->weapons[98].next&&
    !pr->reserved3&&s->world.things->projectiles[native].next==THING_NONE&&
    dm1topaz_word(s->world.things->rawThingData[THING_TYPE_PROJECTILE]+native*8)==THING_NONE&&
    s->world.things->projectiles[native].eventIndex==dm1topaz_word(s->world.things->rawThingData[THING_TYPE_PROJECTILE]+native*8+6)&&
    key_owner_count(s,(unsigned short)(0x3800|native))==0&&dm1matrix_events(s,16,5,1,landingSourceTick+1)==1&&
    (dm1central_square(s,16,5)&8)&&memcmp(pad90,s->world.things->rawThingData[THING_TYPE_SENSOR]+90*8+2,6)==0,
    "F0215 wall impact materializes the very same ordinary Slot with current C14 cell, retires raw/typed C14 and only then queues floor90 CLEAR at actual dispatchGT+1");
   fprintf(stderr,"actual Time Slot landing%04x sourceTick%u observedTick%u floor90due%u switch%d impact%d buzz%d\n",physical,landingSourceTick,s->world.gameTick,landingSourceTick+1,switchSounds,impactSounds,buzzSounds);
  }
  if(!landed)idle(s,1);
 }
 TIME_REQUIRE(landed&&switchSounds==1&&impactSounds==1&&buzzSounds==0,
  "actual object TP and landing have exactly floor90 switch plus metal impact sounds at17,4 and no silent-TP buzz");
 TIME_REQUIRE(dm1gem_projectile_events(s,native)==0,
  "the actually retired thrown C14 has no remaining native movement event owner");
 while(s->world.gameTick<portalClick+12)idle(s,1);
 TIME_REQUIRE(!(dm1central_square(s,16,5)&8)&&dm1central_square(s,16,4)==0xb4&&memcmp(tpBefore,tpRaw,6)==0&&
  chain_has(s,2,17,4,weight)&&dm1cavern_owners(s,weight)==1,
  "real ordinary-weight CLEAR closes pit16,5 and the original timed CLEAR restores silent TP30 without duplicating its payload");
 TIME_REQUIRE(dm1cavern_walk(s,fb,16,3,1)&&dm1gem_raw_sensor(s,94,0xcc5d,0x0001,0xb3c0,0x1be0)&&
  dm1gem_raw_sensor(s,93,0xfffe,0x0001,0xb048,0x1be0)&&(dm1central_square(s,15,3)&8),
  "actual closed first pit and inactive TP admit the party to the original CLEAR0/SET7 second-pit switch");
 /* Let the live guard leave the far side of the open pit while ordinary
  * REST advances every source AI, food and timer owner. */
 TIME_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&s->resting,"ordinary REST begins behind the open source pit");
 for(int restTick=0;restTick<256&&s->resting&&dm1iron_party_alive(s);restTick++)(void)M11_GameView_AdvanceIdleTick(s);
 if(s->resting)TIME_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&!s->resting,"ordinary wake ends bounded rest behind the open pit");
 TIME_REQUIRE(dm1iron_party_alive(s),"bounded native rest retains all original champions");
 tick=s->world.gameTick;
 int shortClick=dm1gem_wall_click(s,fb);
 fprintf(stderr,"actual Time source93 CLEAR0 click%d GT%u->%u pit%02x nativeCLEAR0=%d SET7=%d\n",shortClick,tick,s->world.gameTick,dm1central_square(s,15,3),dm1matrix_events(s,15,3,1,tick),dm1matrix_events(s,15,3,0,tick+7));
 TIME_REQUIRE(shortClick&&s->world.gameTick==tick+1&&s->lastTickResult.preTick==tick&&s->lastTickResult.postTick==tick+1&&dm1matrix_events(s,15,3,1,tick)==0&&
  dm1matrix_events(s,15,3,0,tick+7)==1&&!(dm1central_square(s,15,3)&8),
  "source93 CLEAR0 dispatches in the genuine click END(T), closes its pit and leaves the exact future SET7 queued");
 uint32_t shortClickTick=tick;
 TIME_REQUIRE(!(dm1central_square(s,15,3)&8)&&dm1time_input(s,M12_MENU_INPUT_DOWN,15,3,1)&&s->world.gameTick<=shortClickTick+7&&
  dm1time_input(s,M12_MENU_INPUT_DOWN,14,3,1)&&s->world.gameTick<=shortClickTick+7,
  "actual zero-delay timeline dispatch closes pit15,3 before both ordinary backsteps finish inside the source SET7 window");
 static const int resetPath[][3]={{13,3,0},{13,1,1}};
 TIME_REQUIRE(dm1cavern_path(s,fb,resetPath,2),"verified original corridors reach the genuine reset button without touching the optional original Arrow");
 while(s->world.gameTick<shortClickTick+8)idle(s,1);
 TIME_REQUIRE((dm1central_square(s,15,3)&8)&&dm1time_events(s,15,3,0)==0&&
  dm1gem_raw_sensor(s,479,0xcc67,0x0001,0x3890,0x0010)&&dm1gem_raw_sensor(s,103,0xfffe,0x0001,0xb0d0,0x1bc0)&&
  F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,2,14,1)==0xcddf&&
  !s->world.things->sensors[479].onceOnly&&s->world.things->sensors[479].localMultiple==1,
  "the older SET7 actually reopens the pit before exact non-OnceOnly local479 and TOGGLE103 reset owners are clicked");
 unsigned char resetExpected[2][8];memcpy(resetExpected[0],s->world.things->rawThingData[THING_TYPE_SENSOR]+479*8,8);
 memcpy(resetExpected[1],s->world.things->rawThingData[THING_TYPE_SENSOR]+103*8,8);
 resetExpected[0][0]=0xfe;resetExpected[0][1]=0xff;resetExpected[1][0]=0xdf;resetExpected[1][1]=0xcd;
 unsigned long xp[3][CHAMPION_SKILL_COUNT];for(int hero=0;hero<3;hero++)memcpy(xp[hero],s->world.party.champions[hero].skillExperience,sizeof(xp[hero]));
 tick=s->world.gameTick;
 TIME_REQUIRE(dm1gem_wall_click(s,fb)&&s->world.gameTick==tick+1&&dm1matrix_events(s,15,3,2,tick+1)==1&&s->world.things->sensors[479].sensorType==1&&
  F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,2,14,1)==0xcc67&&
  memcmp(resetExpected[0],s->world.things->rawThingData[THING_TYPE_SENSOR]+479*8,8)==0&&
  memcmp(resetExpected[1],s->world.things->rawThingData[THING_TYPE_SENSOR]+103*8,8)==0,
  "actual reset click rotates103 before479 without disabling either owner and queues the exact delayed pit TOGGLE");
 for(int hero=0;hero<3;hero++)TIME_REQUIRE(memcmp(xp[hero],s->world.party.champions[hero].skillExperience,sizeof(xp[hero]))==0,
  "source localMultiple1 only rotates the real reset list and grants no C10 Steal experience");
 idle(s,2);
 TIME_REQUIRE(!(dm1central_square(s,15,3)&8)&&dm1time_events(s,15,3,0)==0,"actual reset closes pit15,3 with no older pending reopen deadline");
 const struct DungeonGroup_Compat *guard=&s->world.things->groups[68];
 TIME_REQUIRE(guard->creatureType==16&&
  (guard->health[0]?(guard->count==1&&dm1cavern_owners(s,0x1044)==1):
   (guard->next==THING_NONE&&dm1cavern_owners(s,0x1044)==0&&
    dm1topaz_word(s->world.things->rawThingData[THING_TYPE_GROUP]+68*16)==THING_NONE)),
  "the original Trolin guard is either still uniquely owned or has genuinely retired during the timed route");
 TIME_REQUIRE(chain_has(s,2,22,5,0x681d)&&dm1cavern_owners(s,0x681d)==1&&s->world.things->junks[29].type==17&&
  dm1_v1_dungeon_get_object_type_pc34(s->world.things,0x681d)==184&&
  /* a creature that has walked onto the square is linked behind the key */
  dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+29*4+2)==0x0091,
  "original singleton fourth Gold681d has exact subtype17 canonical184 rather than a coin or the preserved Ra key");
 TIME_REQUIRE(dm1time_northern_native_walk(s,fb)&&dm1iron_party_alive(s),
  "every original northern corridor edge follows live Trolin movement, genuine combat or uniquely owned disengagement");
 for(int attempt=0;attempt<8;attempt++) {
  unsigned short members[16],t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,2,22,5);int count=0;
  for(int n=0;t!=THING_NONE&&t!=THING_ENDOFLIST;n++,t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t)) {
   TIME_REQUIRE(n<64,"the actually exposed Gold and any genuine combat loot retain a bounded native floor chain");
   if(THING_GET_TYPE(t)>=THING_TYPE_WEAPON&&THING_GET_TYPE(t)<=THING_TYPE_JUNK){TIME_REQUIRE(count<16,"bounded real fourth-Gold floor-item census");members[count++]=t;}
  }
  M11_GameView_Draw(s,fb,320,200);M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
  TIME_REQUIRE(r.valid&&r.floorItemLane&&dm1heal_click(s,fb,r.destinationX+r.destinationW/2,r.destinationY+r.destinationH/2),
   "ordinary pointer pickup follows the actual native F0115 visible fourth-Gold pile");
  unsigned short picked=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);int known=0;
  for(int i=0;i<count;i++)known|=(picked&0x3fff)==(members[i]&0x3fff);
  TIME_REQUIRE(picked!=THING_NONE&&known&&dm1cavern_owners(s,picked)==1&&!chain_has(s,2,22,5,picked)&&dm1gem_store(s,fb),
   "actual Gold and any original or source-generated neighboring loot move uniquely through cursor to ordinary inventory");
  if((picked&0x3fff)==0x281d)break;
 }
 TIME_REQUIRE(dm1cavern_owners(s,0x281d)==1&&!chain_has(s,2,22,5,0x281d),"fourth original Gold was genuinely obtained and stowed");
 static const int backNorth[][3]={{21,4,3},{20,4,0},{20,2,3},{18,2,0},{18,0,3},{13,0,2},{13,3,1},{16,3,2},{16,6,3},
  {14,6,0},{14,5,3},{12,5,2},{12,6,3},{11,6,2},{11,8,1},{15,8,2},{15,12,2},{15,13,3},{14,13,2},{14,17,0}};
 TIME_REQUIRE(!(dm1central_square(s,15,3)&8)&&!(dm1central_square(s,16,5)&8)&&dm1central_square(s,16,4)==0xb4&&
  (dm1central_square(s,11,7)&4)&&dm1cavern_path(s,fb,backNorth,20)&&
  dm1cavern_owners(s,0x281d)==1&&dm1cavern_owners(s,0x28fe)==1&&dm1cavern_owners(s,weight)==1&&chain_has(s,2,17,4,weight)&&
  memcmp(weightPayload,wr+2,2)==0&&dm1cavern_owners(s,katana)==1&&s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==katana&&
  memcmp(fourthLock,s->world.things->rawThingData[THING_TYPE_SENSOR]+46*8,8)==0&&memcmp(easternDoor,s->world.things->rawThingData[THING_TYPE_DOOR]+32*4,4)==0,
  "reverse the source-safe reset/weight/TP/fakewall corridors with genuine fourth Gold, original Ra, Katana and actual left-behind Star owners preserved");
 for(int item=0;item<retainedCount;item++) {
  unsigned short t=retainedItems[item];int i=THING_GET_INDEX(t);
  TIME_REQUIRE(dm1cavern_owners(s,t)==1||(retainedFood[item]&&dm1cavern_consumed_food[i]&&dm1cavern_owners(s,t)==0&&
   s->world.things->junks[i].next==THING_NONE&&dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+i*4)==THING_NONE),
   "every original carried gear, flask, Ra and food owner survives or has its exact genuinely eaten source lifetime retirement");
 }
 const unsigned char *guardRaw=s->world.things->rawThingData[THING_TYPE_GROUP]+68*16;
 if(guard->health[0])TIME_REQUIRE(dm1cavern_preserve_live_group(s,68),"a genuinely bypassed Time Trolin group preserves exact raw/typed health, count and physical ownership without a kill claim");
 else TIME_REQUIRE(guard->next==THING_NONE&&dm1topaz_word(guardRaw)==THING_NONE&&dm1topaz_word(guardRaw+6)==0&&key_owner_count(s,0x1044)==0,
  "actual Time guard combat retains the original group's raw/typed native retirement after genuine deaths");
 fprintf(stderr,"actual Time fourth Gold central endpoint14,17N tick%u HP%u/%u/%u Gold281d owners1 Ra28fe owners1 Star17,4owners1\n",s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
 return 1;
}
#undef TIME_REQUIRE
#endif
