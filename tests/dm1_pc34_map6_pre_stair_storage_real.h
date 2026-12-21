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
 if(dropped!=3)return 0;
 unsigned short chest=s->world.party.champions[0].inventory[20];
 int chestWeight=0;
 if(THING_GET_TYPE(chest)!=THING_TYPE_CONTAINER||
    !dm1_v1_dungeon_get_object_weight_f0140_pc34(s->world.things,chest,&chestWeight)||
    chestWeight!=66||s->world.party.champions[1].inventory[15]!=THING_NONE)return 0;
 unsigned load0=s->world.party.champions[0].load;
 unsigned load1=s->world.party.champions[1].load;
 if(dm1cavern_owners(s,chest)!=1||!dm1heal_open_inventory(s,fb,0)||
    !dm1heal_click_slot(s,fb,20)||
    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=chest||
    !dm1heal_open_inventory(s,fb,1)||!dm1heal_click_slot(s,fb,15)||
    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=THING_NONE||
    !dm1heal_close_inventory(s,fb,1)||
    s->world.party.champions[0].load+66!=load0||
    s->world.party.champions[1].load!=load1+66||
    s->world.gameTick!=startTick+3||dm1cavern_owners(s,chest)!=1||
    !dm1wt_poison(s))return 0;
 fprintf(stderr,
  "Map6 normal public chest transfer Thing%04x weight66 loadCHANI%u->%u IAIDO%u->%u T%u->%u HP%u/%u/%u\n",
  chest,load0,s->world.party.champions[0].load,load1,
  s->world.party.champions[1].load,startTick,s->world.gameTick,
  s->world.party.champions[0].hp.current,
  s->world.party.champions[1].hp.current,
  s->world.party.champions[2].hp.current);
 return 1;
}

#endif
