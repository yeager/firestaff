#ifndef DM1_PC34_MAP6_PRE_STAIR_STORAGE_REAL_H
#define DM1_PC34_MAP6_PRE_STAIR_STORAGE_REAL_H

/* Preserve the Rockpile Boulders on the original map6 landing before the
 * normal-resource party crosses the eastern stair. Every change uses the
 * inventory and floor input paths, leaving a retrievable physical owner. */
static int dm1m6_store_surplus_boulders_real(M11_GameViewState *s,
                                              unsigned char *fb)
{
 if(!getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES"))return 1;
 if(!pose(s,6,25,25,0)||
    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=THING_NONE)return 0;
 uint32_t startTick=s->world.gameTick;
 int dropped=0;
 for(int hero=0;hero<3;hero++)for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++){
  unsigned short t=s->world.party.champions[hero].inventory[slot];
  int weight=0;
  if(t==THING_NONE||t==THING_ENDOFLIST||THING_GET_TYPE(t)!=THING_TYPE_JUNK||
     s->world.things->junks[THING_GET_INDEX(t)].type!=25||
     !dm1_v1_dungeon_get_object_weight_f0140_pc34(s->world.things,t,&weight)||
     weight!=81)continue;
  unsigned before=s->world.party.champions[hero].load;
  uint32_t tick=s->world.gameTick;
  if(dm1cavern_owners(s,t)!=1||!dm1heal_open_inventory(s,fb,hero)||
     !dm1heal_click_slot(s,fb,slot)||
     DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=t||
     !dm1heal_close_inventory(s,fb,hero)||
     M11_GameView_HandleInput(s,M12_MENU_INPUT_DROP_ITEM)==M11_GAME_INPUT_IGNORED||
     s->world.gameTick!=tick+1||
     DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=THING_NONE||
     !chain_has(s,6,25,25,t)||dm1cavern_owners(s,t)!=1||
     s->world.party.champions[hero].load+81!=before||!dm1wt_poison(s))return 0;
  fprintf(stderr,
   "Map6 normal public Boulder storage hero%d slot%d Thing%04x weight81 load%u->%u owner1 floor25,25 T%u\n",
   hero,slot,t,before,s->world.party.champions[hero].load,s->world.gameTick);
  dropped++;
 }
 fprintf(stderr,"Map6 actual Boulder storage dropped%d T%u\n",dropped,s->world.gameTick);
 /* Prior native routes may have redistributed or consumed the old fixed slots.
  * Transfer a genuine chest only when it improves the donor's move cadence. */
 for(int donor=0;donor<3;donor++)for(int slot=CHAMPION_SLOT_BACKPACK_1;slot<=CHAMPION_SLOT_BACKPACK_17;slot++){
  if(slot==CHAMPION_SLOT_HAND_LEFT||slot==CHAMPION_SLOT_HAND_RIGHT)continue;
  unsigned short chest=s->world.party.champions[donor].inventory[slot];int weight=0;
  if(chest==THING_NONE||THING_GET_TYPE(chest)!=THING_TYPE_CONTAINER||
     !dm1_v1_dungeon_get_object_weight_f0140_pc34(s->world.things,chest,&weight)||weight<=0)continue;
  const struct ChampionState_Compat *from=&s->world.party.champions[donor];
  if(F0841_LIFECYCLE_ComputeMoveTicks_Compat(from->load-weight,from->maxLoad,from->wounds,0)>=dm1ts_move_ticks(s,donor))continue;
  for(int recipient=0;recipient<3;recipient++)if(recipient!=donor){
   const struct ChampionState_Compat *to=&s->world.party.champions[recipient];
   if(F0841_LIFECYCLE_ComputeMoveTicks_Compat(to->load+weight,to->maxLoad,to->wounds,0)>2)continue;
   for(int dest=CHAMPION_SLOT_BACKPACK_1;dest<=CHAMPION_SLOT_BACKPACK_17;dest++){
    if(dest==CHAMPION_SLOT_HAND_LEFT||dest==CHAMPION_SLOT_HAND_RIGHT||to->inventory[dest]!=THING_NONE)continue;
    unsigned loadFrom=from->load,loadTo=to->load;uint32_t tick=s->world.gameTick;
    if(dm1cavern_owners(s,chest)!=1||!dm1heal_open_inventory(s,fb,donor)||
       !dm1heal_click_slot(s,fb,slot)||DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=chest||
       !dm1heal_open_inventory(s,fb,recipient)||!dm1heal_click_slot(s,fb,dest)||
       DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=THING_NONE||
       !dm1heal_close_inventory(s,fb,recipient)||s->world.gameTick!=tick||
       s->world.party.champions[donor].load+weight!=loadFrom||
       s->world.party.champions[recipient].load!=loadTo+weight||dm1cavern_owners(s,chest)!=1||!dm1wt_poison(s))return 0;
    fprintf(stderr,"Map6 actual chest Thing%04x weight%d hero%d->%d load%u->%u/%u->%u T%u\n",
     chest,weight,donor,recipient,loadFrom,s->world.party.champions[donor].load,loadTo,s->world.party.champions[recipient].load,tick);
    return 1;
   }
  }
 }

 return 1;
}

#endif
