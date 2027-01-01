#ifndef DM1_PC34_MAP6_FOOD_REST_REAL_H
#define DM1_PC34_MAP6_FOOD_REST_REAL_H

/* Source-owned floor food and native sleep before the normal map7 key route. */
static int dm1m7_share_load_after_key_real(M11_GameViewState *s,unsigned char *fb)
{
 if(s->world.party.mapIndex!=7||!dm1iron_party_alive(s))return 0;
 fprintf(stderr,"Map7 normal load start load%u/%u/%u max%u/%u/%u ticks%d/%d/%d T%u\n",s->world.party.champions[0].load,s->world.party.champions[1].load,s->world.party.champions[2].load,s->world.party.champions[0].maxLoad,s->world.party.champions[1].maxLoad,s->world.party.champions[2].maxLoad,dm1ts_move_ticks(s,0),dm1ts_move_ticks(s,1),dm1ts_move_ticks(s,2),s->world.gameTick);
 for(int n=0;n<20&&(dm1ts_move_ticks(s,0)>2||dm1ts_move_ticks(s,1)>2);n++){
  int donor=dm1ts_move_ticks(s,0)>=dm1ts_move_ticks(s,1)?0:1;
  if(dm1ts_move_ticks(s,donor)<=2)donor=1-donor;
  int bestSlot=-1,bestDest=-1,bestWeight=-1,bestImproves=0;unsigned short bestThing=THING_NONE;
  for(int slot=CHAMPION_SLOT_BACKPACK_1;slot<=CHAMPION_SLOT_BACKPACK_17;slot++){
   unsigned short t=s->world.party.champions[donor].inventory[slot];int weight=0;
   if(t==THING_NONE||t==THING_ENDOFLIST||!dm1_v1_dungeon_get_object_weight_f0140_pc34(s->world.things,t,&weight)||weight<=0||
      (s->world.party.champions[2].load+weight)*8>s->world.party.champions[2].maxLoad*5)continue;
   for(int dest=CHAMPION_SLOT_BACKPACK_1;dest<=CHAMPION_SLOT_BACKPACK_17;dest++)if(s->world.party.champions[2].inventory[dest]==THING_NONE){
    unsigned short feet=s->world.party.champions[donor].inventory[CHAMPION_SLOT_FEET];int feetIcon=feet==THING_NONE?0:M11_GameView_GetObjectIconIndexForThing(s,feet);int projected=F0841_LIFECYCLE_ComputeMoveTicks_Compat(s->world.party.champions[donor].load-weight,s->world.party.champions[donor].maxLoad,s->world.party.champions[donor].wounds,feetIcon);int improves=projected<dm1ts_move_ticks(s,donor);if(bestWeight<0||(improves&&!bestImproves)||(improves==bestImproves&&(improves?weight<bestWeight:weight>bestWeight))){bestThing=t;bestSlot=slot;bestDest=dest;bestWeight=weight;bestImproves=improves;}break;
   }
  }
  if(bestSlot<0)return 0;
  unsigned from=s->world.party.champions[donor].load,to=s->world.party.champions[2].load,tick=s->world.gameTick;
  if(dm1cavern_owners(s,bestThing)!=1||!dm1heal_open_inventory(s,fb,donor)||!dm1heal_click_slot(s,fb,bestSlot)||
     DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=bestThing||!dm1heal_open_inventory(s,fb,2)||
     !dm1heal_click_slot(s,fb,bestDest)||DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=THING_NONE||
     !dm1heal_close_inventory(s,fb,2)||s->world.party.champions[donor].load+bestWeight!=from||
     s->world.party.champions[2].load!=to+bestWeight||s->world.gameTick!=tick||
     dm1cavern_owners(s,bestThing)!=1)return 0;
  fprintf(stderr,"Map7 normal load transfer Thing%04x weight%d hero%d slot%d->WUUFslot%d loads%u->%u/%u->%u ticks%d/%d/%d T%u\n",bestThing,bestWeight,donor,bestSlot,bestDest,from,s->world.party.champions[donor].load,to,s->world.party.champions[2].load,dm1ts_move_ticks(s,0),dm1ts_move_ticks(s,1),dm1ts_move_ticks(s,2),s->world.gameTick);
 }
 return dm1ts_move_ticks(s,0)<=2&&dm1ts_move_ticks(s,1)<=2&&dm1ts_move_ticks(s,2)<=2;
}
static int dm1m6_eat_near_stair_food_real(M11_GameViewState *s,unsigned char *fb)
{
 if(!pose(s,6,25,25,0)||!dm1wt_poison(s))return 0;
 const unsigned short foods[2]={0x288c,0x288d};
 for(int i=0;i<2;i++)if(!chain_has(s,6,28,24,foods[i])||dm1cavern_owners(s,foods[i])!=1)return 0;
 unsigned start=s->world.gameTick;
 if(!dm1fd_walk_to_square(s,6,28,24))return 0;
 fprintf(stderr,"Map6 normal source food walk T%u->%u pose%d,%d HP%u/%u/%u food%d/%d/%d\n",start,s->world.gameTick,s->world.party.mapX,s->world.party.mapY,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.party.champions[0].food,s->world.party.champions[1].food,s->world.party.champions[2].food);
 int eaten=0,stowed=0;
 for(int pickup=0;pickup<8&&eaten<2;pickup++){
  unsigned tick=s->world.gameTick;
  if(M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM)==M11_GAME_INPUT_IGNORED)return 0;
  unsigned short t=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
  int nutrition=dm1_inventory_food_amount_from_icon_pc34(M11_GameView_GetObjectIconIndexForThing(s,t));
  fprintf(stderr,"Map6 normal source food pile pickup T%u->%u Thing%04x nutrition%d owner%d\n",tick,s->world.gameTick,t,nutrition,dm1cavern_owners(s,t));
  if((t&0x3fff)==foods[0]||(t&0x3fff)==foods[1]){
   int recipient=(getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_ARRIVAL_ONLY")||getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_AFTER_REST"))&&eaten==1?2:1;
   recipient=dm1_hungriest(s,recipient);
   if(!dm1west_eat_cursor(s,fb,t,recipient))return 0;
   fprintf(stderr,"Map6 normal hero%d native food Thing%04x gain%d food%d HP%u/%u/%u T%u\n",recipient,t,nutrition,s->world.party.champions[recipient].food,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.gameTick);
   eaten++;
  }else{
   if(t==THING_NONE||t==THING_ENDOFLIST||dm1cavern_owners(s,t)!=1||!dm1gem_store(s,fb)||dm1cavern_owners(s,t)!=1)return 0;
   fprintf(stderr,"Map6 normal public intervening pile item stored Thing%04x uniqueOwner1 T%u\n",t,s->world.gameTick);
   stowed++;
  }
 }
 if(eaten!=2){fprintf(stderr,"Map6 normal source food pile bound eaten%d stowed%d T%u\n",eaten,stowed,s->world.gameTick);return 0;}
 return dm1wt_poison(s)&&dm1cavern_owners(s,foods[0])==0&&dm1cavern_owners(s,foods[1])==0;
}
/* Map6 has its own live groups. The older nearest helper scans map3. */
static int dm1m6_nearest_group(const M11_GameViewState *s,int x,int y)
{
 int best=64;
 for(int gx=0;gx<s->world.dungeon->maps[6].width;gx++)
  for(int gy=0;gy<s->world.dungeon->maps[6].height;gy++)
   if(dm1m4_group(s,6,gx,gy)>=0){
    int d=abs(gx-x)+abs(gy-y);if(d<best)best=d;
   }
 return best;
}
static int dm1m6_rest_after_food_real(M11_GameViewState *s)
{
 if(!pose(s,6,28,24,s->world.party.direction)||!dm1iron_party_alive(s)||
    dm1m6_nearest_group(s,28,24)<2)return 0;
 unsigned start=s->world.gameTick;
 unsigned hp[3],mana[3],stamina[3];
 for(int i=0;i<3;i++){hp[i]=s->world.party.champions[i].hp.current;
  mana[i]=s->world.party.champions[i].mana.current;
  stamina[i]=s->world.party.champions[i].stamina.current;}
 if(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)==M11_GAME_INPUT_IGNORED||!s->resting)return 0;
 unsigned elapsed=0;
 for(;elapsed<512&&((getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_ARRIVAL_ONLY")||getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_AFTER_REST"))?elapsed<384:(elapsed<160||s->world.party.champions[0].mana.current<12));elapsed++){
  if(dm1m6_nearest_group(s,28,24)<3||!s->resting||!dm1iron_party_alive(s))break;
  if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)return 0;
 }
 if((s->resting&&M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)==M11_GAME_INPUT_IGNORED)||s->resting||
    s->world.gameTick!=start+elapsed||!dm1iron_party_alive(s))return 0;
 fprintf(stderr,"Map6 normal native REST T%u->%u HP%u/%u/%u->%u/%u/%u mana%u/%u/%u->%u/%u/%u stamina%u/%u/%u->%u/%u/%u nearest%d\n",
   start,s->world.gameTick,hp[0],hp[1],hp[2],
   s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,
   mana[0],mana[1],mana[2],s->world.party.champions[0].mana.current,s->world.party.champions[1].mana.current,s->world.party.champions[2].mana.current,
   stamina[0],stamina[1],stamina[2],s->world.party.champions[0].stamina.current,s->world.party.champions[1].stamina.current,s->world.party.champions[2].stamina.current,
   dm1m6_nearest_group(s,28,24));
 return s->world.party.champions[0].mana.current>=mana[0]&&
        s->world.party.champions[1].mana.current>=mana[1]&&
        s->world.party.champions[2].mana.current>=mana[2]&&
        s->world.party.champions[0].stamina.current>stamina[0]&&
        ((getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_ARRIVAL_ONLY")||getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_AFTER_REST"))||s->world.party.champions[1].stamina.current>stamina[1])&&
        s->world.party.champions[2].stamina.current>stamina[2];
}

#endif
