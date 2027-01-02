#ifndef DM1_PC34_MAP5_TIMED_SOLID_REAL_H
#define DM1_PC34_MAP5_TIMED_SOLID_REAL_H
/* Timed native source continuation. Standing on a real stable open
 * door between the two pads allows two separate actual off windows. */
#define TS_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Timed Solid: %s map%d:%d,%d,d%d GT%u HP%u/%u/%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);dm1m4_frontier(s);return 0;}}while(0)
static int dm1ts_event(M11_GameViewState *s,int kind,int effect,int x,int y,int cell,uint32_t due)
{int n=0;for(int q=0;q<dm1wt_event_rows(s);q++){struct TimelineEvent_Compat e;if(dm1wt_event_at(s,q,&e))n+=e.kind==TIMELINE_EVENT_SQUARE_STATE&&e.mapIndex==5&&e.mapX==x&&e.mapY==y&&e.aux0==kind&&e.aux1==effect&&e.cell==cell&&e.fireAtTick==due;}return n;}
static int dm1ts_move_ticks(const M11_GameViewState *s,int hero)
{
 const struct ChampionState_Compat *c=&s->world.party.champions[hero];
 unsigned short feet=c->inventory[CHAMPION_SLOT_FEET];
 int icon=feet==THING_NONE?0:M11_GameView_GetObjectIconIndexForThing(s,feet);
 return F0841_LIFECYCLE_ComputeMoveTicks_Compat(c->load,c->maxLoad,c->wounds,icon);
}
/* An earlier fight can leave a champion with a wounded foot, which costs an
 * extra tick per step at any load. Cure it the way a player must: WUUF brews
 * Lo Vi in the carried flask, the wounded champion drinks, and when WUUF is
 * out of mana the party waits. Each dose heals a wound only by chance. */
static int dm1ts_heal_feet(M11_GameViewState *s,unsigned char *fb)
{
 for(int dose=0;dose<64;dose++){
  int hurt=-1;
  for(int h=0;h<3&&hurt<0;h++)if(s->world.party.champions[h].wounds&0x20)hurt=h;
  if(hurt<0)return 1;
  if(s->world.things->potions[21].type!=14){
   for(int wait=0;wait<4096&&s->world.party.champions[2].mana.current<4;wait++)
    if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||!dm1wt_poison(s))return 0;
   if(!dm1prisoner_prepare_potion(s,fb,1))return 0;
  }
  if(!dm1cavern_drink_ready_vi(s,fb,hurt)||!dm1wt_poison(s))return 0;
  fprintf(stderr,"Timed Solid foot wound hero%d dose%d wounds%u GT%u\n",hurt,dose+1,s->world.party.champions[hurt].wounds,s->world.gameTick);
 }
 return 0;
}
static int dm1ts_prepare_load(M11_GameViewState *s,unsigned char *fb)
{
 int rationSlot=-1;unsigned short ration=THING_NONE;
 for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++){
  unsigned short t=s->world.party.champions[2].inventory[slot];
  if(t==THING_NONE||t==THING_ENDOFLIST||THING_GET_TYPE(t)!=THING_TYPE_JUNK)continue;
  if(dm1_inventory_food_amount_from_icon_pc34(M11_GameView_GetObjectIconIndexForThing(s,t))==820){ration=t;rationSlot=slot;break;}
 }
 /* The normal route may already have consumed the original ration.
  * Movement cadence depends on load and wounds, so feed only when present. */
 if(rationSlot>=0)
  TS_REQUIRE(dm1cavern_owners(s,ration)==1&&dm1heal_open_inventory(s,fb,2)&&
   dm1heal_click_slot(s,fb,rationSlot)&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==ration&&
   dm1west_eat_cursor(s,fb,ration,2),"the actual carried ration feeds WUUF through the native mouth");

 TS_REQUIRE(dm1ts_heal_feet(s,fb),"ordinary Vi doses heal every foot wound that slows the party");
 /* Whoever is too heavily laden hands things to the others. */
 for(int transfer=0;transfer<3*CHAMPION_SLOT_COUNT;transfer++){
  const int from=dm1ts_move_ticks(s,1)>2?1:dm1ts_move_ticks(s,2)>2?2:0;
  if(dm1ts_move_ticks(s,from)<=2)break;
  int bestSlot=-1,bestOwner=-1,bestDestination=-1,bestWeight=-1;
  for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++){
   if(slot==CHAMPION_SLOT_ACTION_HAND||slot==CHAMPION_SLOT_HAND_LEFT)continue;
   unsigned short item=s->world.party.champions[from].inventory[slot];int weight=0;
   if(item==THING_NONE||item==THING_ENDOFLIST||!dm1_v1_dungeon_get_object_weight_f0140_pc34(s->world.things,item,&weight)||weight<=0)continue;
   for(int owner=0;owner<3;owner++){
    if(owner==from)continue;
    const struct ChampionState_Compat *recipient=&s->world.party.champions[owner];
    if((recipient->load+weight)*8>recipient->maxLoad*5)continue;
    for(int dest=CHAMPION_SLOT_BACKPACK_1;dest<=CHAMPION_SLOT_BACKPACK_17;dest++)if(dest!=CHAMPION_SLOT_HAND_LEFT&&dest!=CHAMPION_SLOT_HAND_RIGHT&&recipient->inventory[dest]==THING_NONE){
     if(weight>bestWeight){bestSlot=slot;bestOwner=owner;bestDestination=dest;bestWeight=weight;}break;
    }
   }
  }
  TS_REQUIRE(bestSlot>=0,"source-owned pack weight can be shared without making another hero the movement limiter");
  unsigned short item=s->world.party.champions[from].inventory[bestSlot];unsigned before=s->world.party.champions[from].load,received=s->world.party.champions[bestOwner].load;uint32_t tick=s->world.gameTick;
  TS_REQUIRE(dm1cavern_owners(s,item)==1&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&dm1heal_open_inventory(s,fb,from)&&dm1heal_click_slot(s,fb,bestSlot)&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==item&&s->world.party.champions[from].inventory[bestSlot]==THING_NONE&&dm1heal_open_inventory(s,fb,bestOwner)&&dm1heal_click_slot(s,fb,bestDestination)&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&s->world.party.champions[bestOwner].inventory[bestDestination]==item&&dm1heal_close_inventory(s,fb,bestOwner)&&dm1cavern_owners(s,item)==1&&s->world.party.champions[from].load+bestWeight==before&&s->world.party.champions[bestOwner].load==received+bestWeight&&s->world.gameTick==tick,"ordinary inventory UI transfers exactly one original load without time, duplication or resource writes");
  fprintf(stderr,"Timed Solid genuine load share Thing%04x weight%d hero%dslot%d->hero%dslot%d load%u->%u recipient%u->%u ticks%d/%d/%d GT%u\n",item,bestWeight,from,bestSlot,bestOwner,bestDestination,before,s->world.party.champions[from].load,received,s->world.party.champions[bestOwner].load,dm1ts_move_ticks(s,0),dm1ts_move_ticks(s,1),dm1ts_move_ticks(s,2),s->world.gameTick);
 }
 TS_REQUIRE(dm1ts_move_ticks(s,0)<=2&&dm1ts_move_ticks(s,1)<=2&&dm1ts_move_ticks(s,2)<=2,"real loaded champions permit two-tick native movement during the four-tick pad window");return 1;
}
static int dm1ts_bridge(M11_GameViewState *s,unsigned char *fb,int finalY)
{
 unsigned char *door=&s->world.dungeon->tiles[5].squareData[21*s->world.dungeon->maps[5].height+5];
 for(int decision=0;decision<192&&!pose(s,5,21,finalY,0);decision++){
  TS_REQUIRE(dm1wt_poison(s)&&s->world.party.mapIndex==5&&s->world.party.mapX==21&&s->world.party.mapY>=3&&s->world.party.mapY<=7&&s->world.party.direction==0,"only actual source portal displacements and real corridor input define this bounded timing attempt");
  int y=s->world.party.mapY;
  if(decision%16==0)fprintf(stderr,"Timed Solid actual attempt%d goalY%d GT%u partyY%d pad153%02x pad155%02x Door131state%d gate%d\n",decision,finalY,s->world.gameTick,y,s->world.dungeon->tiles[5].squareData[21*s->world.dungeon->maps[5].height+6],s->world.dungeon->tiles[5].squareData[21*s->world.dungeon->maps[5].height+4],*door&7,s->dm1V1MovementPipeline.disabledMovementTicks);
  if(y==6&&(*door&7)==4){TS_REQUIRE(s->world.things->doors[131].button&&dm1topaz_word(s->world.things->rawThingData[0]+131*4+2)==0x0060&&dm1heal_click(s,fb,167,81),"only the actual adjacent Door131 button starts native opening; a portal return remains a real displacement");continue;}
  int canMove=0;
  if((y==7||y==5)&&!s->dm1V1MovementPipeline.disabledMovementTicks&&!s->dm1V1MovementPipeline.projectileDisabledMovementTicks){int target=y-1;unsigned char tile=s->world.dungeon->tiles[5].squareData[21*s->world.dungeon->maps[5].height+target];canMove=!(tile&8)&&dm1m4_group(s,5,21,target)<0;}
  if((y==6&&(*door&7)==0)||y==4)canMove=!s->dm1V1MovementPipeline.disabledMovementTicks&&!s->dm1V1MovementPipeline.projectileDisabledMovementTicks&&dm1m4_group(s,5,21,y-1)<0;
  if(canMove)TS_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"an actually inactive pad or open door admits real movement, including any subsequently due resident-party C08");
  else TS_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"ordinary phases wait for true pad/door/gate outcomes, never artificial deadlines");
 }
 return pose(s,5,21,finalY,0);
}
static int dm1_pc34_map5_timed_solid_real(M11_GameViewState *s,unsigned char *fb)
{
 TS_REQUIRE(pose(s,5,25,12,0)&&dm1wt_poison(s),"resume the actual three-Iron checkpoint");dm1m4_frontier(s);
 for(int h=0;h<3;h++){const struct ChampionState_Compat *c=&s->world.party.champions[h];fprintf(stderr,"Timed Solid start hero%d stamina%u/%u food%d load%u/%u wounds%u nativeTicks%u\n",h,c->stamina.current,c->stamina.maximum,c->food,c->load,c->maxLoad,c->wounds,F0841_LIFECYCLE_ComputeMoveTicks_Compat(c->load,c->maxLoad,c->wounds,0));}
 TS_REQUIRE(dm1ts_prepare_load(s,fb),"source-paid food and unique inventory transfers prepare actual movement cadence before the live clock");
 unsigned short retained[3*CHAMPION_SLOT_COUNT];int count=0;for(int h=0;h<3;h++)for(int k=0;k<CHAMPION_SLOT_COUNT;k++){unsigned short t=s->world.party.champions[h].inventory[k];if(t!=THING_NONE){TS_REQUIRE(dm1cavern_owners(s,t)==1,"all remaining original carried lifetimes start unique after the three specific Iron consumptions");retained[count++]=t;}}
 TS_REQUIRE(dm1rr_walk(s,25,8,3)&&dm1rr_walk(s,23,8,3),"ordinary current-C04 corridor crosses the truly initially open Door130 without inventing a button");
 /* PC 3.4 drives the two pads with three wall gates and a four-tick clock.
  * Atari ST and Amiga send a creature around a ring of teleporters instead:
  * floor400 opens the one at 19,6. */
 const int wallClock=dm1g3_sensor(s,400,0x0d8e,0x0003,0x10cc,0x2cc0);
 TS_REQUIRE((s->world.dungeon->tiles[5].squareData[24*s->world.dungeon->maps[5].height+8]&7)==0&&dm1topaz_word(s->world.things->rawThingData[0]+130*4+2)==0x0027&&(wallClock||dm1g3_sensor(s,400,0x0d8e,0x0003,0x10c4,0x34c0))&&dm1g3_sensor(s,398,0xfffe,0x0003,0x104c,0x4600),"the original active floor Once owners400/398 remain intact before the genuine clock entry");
 TS_REQUIRE(dm1cavern_wait_step_gate(s)&&dm1m4_group(s,5,22,8)<0,"the real next floor edge is unoccupied after its actual gate");uint32_t t=s->world.gameTick;
 TS_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED&&pose(s,5,22,8,3)&&s->world.gameTick==t+1&&dm1wt_poison(s),"ordinary translation onto22,8 really triggers the two floor source owners");
 TS_REQUIRE(s->world.things->sensors[400].sensorType==0&&s->world.things->sensors[398].sensorType==0&&dm1topaz_word(s->world.things->rawThingData[3]+400*8+2)==0&&dm1topaz_word(s->world.things->rawThingData[3]+398*8+2)==0&&(!wallClock||dm1ts_event(s,6,1,19,5,0,t+1)==1),"Once floor400 owns exact C06CLEAR wall19,5/cell0 at commandT+1 while398 closes the real eastern door");
 uint32_t dispatchT=s->world.gameTick;
 TS_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s)&&(!wallClock||(s->world.things->sensors[402].sensorData==0&&s->world.things->sensors[310].sensorData==0&&s->world.things->sensors[127].sensorData==0)),"the real first C06 changes all three native C005 masks to zero");
 TS_REQUIRE(!wallClock||(dm1ts_event(s,8,2,21,6,0,dispatchT+3)==1&&dm1ts_event(s,8,2,21,4,0,dispatchT+3)==1&&dm1ts_event(s,6,1,19,5,3,dispatchT+4)==1),"the three original AND owners enqueue both pad TOGGLEs and the exact four-tick self clock with canonical target cells");
 fprintf(stderr,"Timed Solid actual clock floorT%u dispatchT%u TP153/155due%u selfC06due%u\n",t,dispatchT,dispatchT+3,dispatchT+4);
 TS_REQUIRE(dm1rr_walk(s,21,7,0)&&dm1ts_bridge(s,fb,5)&&dm1ts_bridge(s,fb,3),"real public input traverses two separate actual pad-off windows using the genuinely opened middle door");
 TS_REQUIRE(dm1rr_walk(s,20,3,3)&&chain_has(s,5,20,3,0xe88f)&&dm1cavern_owners(s,0x288f)==1&&s->world.things->junks[143].type==11&&dm1topaz_word(s->world.things->rawThingData[10]+143*4+2)==0x008b,"original SolidE88F has one actual floor owner and genuine subtype11 payload008B");
 TS_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM)!=M11_GAME_INPUT_IGNORED&&(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==0x288f&&M11_GameView_GetObjectIconIndexForThing(s,0x288f)==178&&!chain_has(s,5,20,3,0xe88f)&&dm1gem_store(s,fb)&&dm1cavern_owners(s,0x288f)==1,"actual native floor pickup/stow preserves the exact Solid178 key as one carried lifetime");
 for(int k=0;k<count;k++)TS_REQUIRE(dm1cavern_owners(s,retained[k])==1,"the actual timed puzzle never spends any previous carried owner");
 dm1m4_stats(s,"actualTimedSolid");dm1m4_frontier(s);fprintf(stderr,"Timed Solid PASS real clock/two pads/Door131 and original Solid178 carried GT%u\n",s->world.gameTick);return 1;
}
#undef TS_REQUIRE

#endif
