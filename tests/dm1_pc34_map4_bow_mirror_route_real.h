/* Authentic upper-stair Bow shortcut and original Mirror teleporter
 * sequence. Current Worm owners remain live during the finite six-cell lure;
 * each portal is independently resolved and then traversed with public input. */
#ifndef DM1_PC34_MAP4_BOW_MIRROR_ROUTE_REAL_H
#define DM1_PC34_MAP4_BOW_MIRROR_ROUTE_REAL_H
/* ReDMCSB CLIKVIEW.C F0373 selects the rendered pile top, which can differ
 * from the raw chain head; PANEL.C F0349 gives the source food amount. */
static int dm1m4_eat_native_round_at_bow_waypoint(M11_GameViewState *s,unsigned char *fb)
{
 if(!getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES"))return 1;
 fprintf(stderr,"Map4 normal Round waypoint nearest%d pose%d:%d,%d,d%d fighterHP%u floorFirst%04x T%u\n",
  dm1wt_nearest(s,8,9),s->world.party.mapIndex,s->world.party.mapX,
  s->world.party.mapY,s->world.party.direction,s->world.party.champions[1].hp.current,
  F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,3,8,9),s->world.gameTick);
 if(!pose(s,3,8,9,1))return 0;
 int eaten=0;
 for(int dose=0;dose<3;dose++){
  if(dm1wt_nearest(s,8,9)<3||
     DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=THING_NONE)break;
  unsigned short rounds[32];int roundCount=0;
  unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,3,8,9);
  for(int n=0;t!=THING_ENDOFLIST&&t!=THING_NONE&&n<32;
      n++,t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t))
   if(THING_GET_TYPE(t)==THING_TYPE_JUNK&&
      s->world.things->junks[THING_GET_INDEX(t)].type==34&&
      dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+THING_GET_INDEX(t)*4+2)==34&&
      dm1cavern_owners(s,t)==1)rounds[roundCount++]=t;
  if(!roundCount)break;
  int food=s->world.party.champions[1].food;
  uint32_t tick=s->world.gameTick;
  uint64_t cursor=s->world.dm1RuntimeEventSequence;
  int picked=M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM);
  unsigned short round=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
  int original=0;
  for(int i=0;i<roundCount;i++)original|=(round&0x3fff)==(rounds[i]&0x3fff);
  fprintf(stderr,"Map4 normal Round pickup result%d held%04x original%d candidates%d T%u->%u\n",
   picked,round,original,roundCount,tick,s->world.gameTick);
  if(picked==M11_GAME_INPUT_IGNORED||s->world.gameTick!=tick+1||!original||
     chain_has(s,3,8,9,round)||!dm1prisoner_tail_events(s,cursor)||
     !dm1west_eat_cursor(s,fb,round,1)||
     s->world.party.champions[1].food!=food+350||
     !dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s))return 0;
  ++eaten;
  fprintf(stderr,"Map4 normal native Worm Round dose%d fed IAIDO Thing%04x food%d->%d T%u->%u\n",
   eaten,round,food,s->world.party.champions[1].food,tick,s->world.gameTick);
 }
 return eaten>0;
}
/* dm1m3_walk_one reports a source-observed blocked move as progress so
 * encounter callers can react to a newly arriving live group. A fixed route
 * must keep its waypoint until the real party reaches it. Every retry below
 * is another ordinary input/tick and replans against current occupancy. */
static int dm1m4_reach_map3(M11_GameViewState *s,unsigned char *fb,int x,int y,int d)
{
 for(int attempt=0;attempt<512&&!pose(s,3,x,y,d);attempt++) {
  if(!dm1m3_walk_one(s,x,y,d,0)) {
   int blocker=-1,nearest=100000;
   for(int gi=0;gi<s->world.things->groupCount;gi++)if(s->world.things->groups[gi].health[0]&&s->world.things->groups[gi].creatureType==15) {
    int gx,gy;if(locate_group(s,gi,&gx,&gy,NULL)!=3)continue;
    int partyDistance=abs(gx-s->world.party.mapX)+abs(gy-s->world.party.mapY);
    if(partyDistance<nearest){nearest=partyDistance;blocker=gi;}
   }
   if(blocker<0) {
    /* Some other creature is in the way: give it time to move on. */
    if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||!dm1wt_poison(s))return 0;
    continue;
   }
   fprintf(stderr,"Map4 Bow route: live Worm C04#%d blocks map3 waypoint%d,%d; use native Worm encounter\n",blocker,x,y);
   if(!dm1wt_worm(s,fb,blocker,x,y,d))return 0;
  } else if(!dm1m3_walk_one(s,x,y,d,1))return 0;
 }
 if(pose(s,3,x,y,d))return 1;
 fprintf(stderr,"Map4 Bow route: blocked live map3 waypoint %d,%d,d%d party%d,%d,d%d GT%u\n",
  x,y,d,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);
 return 0;
}
static int dm1m4_bow_mirror_route(M11_GameViewState *s,unsigned char *fb)
{
 int bow=0;for(int h=0;h<3;h++)for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++){unsigned short t=s->world.party.champions[h].inventory[slot];if(t!=THING_NONE&&M11_GameView_GetObjectIconIndexForThing(s,t)==49)bow=1;}
 if(!bow){
  M4_REQUIRE(dm1m4_walk(s,4,0,13,1)&&dm1m4_walk(s,4,2,13,0)&&dm1m4_stairs(s,3,7,12,3)&&dm1m4_reach_map3(s,fb,6,12,0),"real upper shortcut reaches the actual south-facing wall actuator");
  M4_REQUIRE(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&chain_has(s,3,6,11,0x8e1c)&&dm1g3_sensor(s,540,0xfffe,0x0002,0xb0e0,0x6140)&&dm1m3_square(s,5,12)==0xc0,"native empty-hand button540 and closed fakewall retain original source bytes");
  M11_GameView_Draw(s,fb,320,200);uint32_t t=s->world.gameTick;
  int mx=0,my=0,elem=0,ord=0,portrait=0,inscription=0,floorOrd=0;
  DM1_WallOrnamentHostMaterialReceiptPc34 material;DM1_WallOrnamentZoneBlitPc34 zone;
  M4_REQUIRE(M11_GameView_ProbeViewportRenderMetadata(s,1,0,&mx,&my,&elem,&ord,&portrait,&inscription,&floorOrd)&&
   mx==6&&my==11&&elem==DUNGEON_ELEMENT_WALL&&ord>0&&ord<=16&&
   s->ornamentCacheLoaded[3]&&s->dm1PcWallOrnamentLayoutStatus>0,
   "native front-wall ornament metadata owns the original button click");
  int global=s->wallOrnamentIndices[3][ord-1];
  int set=dm1_v1_wall_ornament_coord_set_index_pc34(global);
  M4_REQUIRE(set>=0&&set<=8&&dm1_v1_wall_ornament_native_material_pc34(global,12,&material),
   "original map ornament resolves to its PC34 F0791 graphic and coordinate set");
  const M11_AssetSlot *slot=M11_AssetLoader_Load(&s->assetLoader,(unsigned)material.plan.graphicIndex);
  M4_REQUIRE(slot&&slot->loaded&&dm1_v1_wall_ornament_layout_zone_pc34(
   s->dm1PcWallOrnamentLayout[set*15+14],slot->width,slot->height,&zone)&&
   dm1heal_click(s,fb,zone.dstX+zone.width/2,33+zone.dstY+zone.height/2)&&
   s->world.gameTick==t+1,"actual F0791 ornament receives F0372/F0275 click and ends one source phase");
  int queued=0;for(int q=0;q<dm1wt_event_rows(s);q++){struct TimelineEvent_Compat payload;if(!dm1wt_event_at(s,q,&payload))continue;const struct TimelineEvent_Compat *e=&payload;queued+=e->kind==TIMELINE_EVENT_SQUARE_STATE&&e->mapIndex==3&&e->mapX==5&&e->mapY==12&&e->aux0==7&&e->aux1==0&&e->cell==0&&e->fireAtTick==t+1;}
  M4_REQUIRE(queued==1&&M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&(dm1m3_square(s,5,12)&4)&&dm1wt_poison(s),"real C07 at T+1 opens the original shortcut before crossing");
  static const int way[][3]={{0,12,0},{0,10,1},{1,10,0},{1,9,1},{5,9,2},{5,10,1},{8,10,0},{8,9,1},{10,9,0}};
  for(unsigned k=0;k<sizeof(way)/sizeof(way[0]);k++){
   M4_REQUIRE(dm1m4_reach_map3(s,fb,way[k][0],way[k][1],way[k][2]),"ordinary source corridors follow actual movement and retain each blocked waypoint until reached");
   if(k==7)M4_REQUIRE(dm1m4_eat_native_round_at_bow_waypoint(s,fb),
    "one real Worm Round feeds IAIDO at the already reached Bow waypoint");
  }
  M4_REQUIRE(chain_has(s,3,10,9,0x9424)&&dm1cavern_owners(s,0x1424)==1&&dm1topaz_word(s->world.things->rawThingData[5]+36*4+2)==0x0099&&M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM)!=M11_GAME_INPUT_IGNORED&&(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==0x1424&&M11_GameView_GetObjectIconIndexForThing(s,0x1424)==49&&!chain_has(s,3,10,9,0x9424)&&dm1gem_store(s,fb)&&dm1cavern_owners(s,0x1424)==1,"actual F0373/F0115 picks the native WEAPON25 Bow, preserves payload and stows its one original owner");
  M4_REQUIRE(dm1m4_reach_map3(s,fb,0,12,1)&&dm1m4_reach_map3(s,fb,6,12,1)&&dm1m4_stairs(s,4,2,12,2)&&dm1m4_walk(s,4,0,13,0),"real shortcut return uses independent stairs handoff, never pose installation");
 }
 static const int entry[][3]={{0,10,1},{4,10,2},{4,12,1},{12,12,2},{12,13,1},{15,13,2},{15,15,3},{12,15,3}};
 for(unsigned k=0;k<sizeof(entry)/sizeof(entry[0]);k++)M4_REQUIRE(dm1m4_walk(s,4,entry[k][0],entry[k][1],entry[k][2]),"source entry corridors approach Treasure Stores against current cold groups");
 M4_REQUIRE(chain_has(s,4,11,15,0x003f)&&dm1topaz_word(s->world.things->rawThingData[THING_TYPE_DOOR]+63*4+2)==0x0065&&s->world.things->doors[63].button,"original West Door63 has a genuine source button, not a keyless invented passage");
 unsigned char *square=&s->world.dungeon->tiles[4].squareData[11*s->world.dungeon->maps[4].height+15];
 if((*square&7)==4)M4_REQUIRE(dm1heal_click(s,fb,167,81),"actual rendered Door63 button begins native C01 animation");
 for(int wait=0;wait<64&&(*square&7);wait++)M4_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"real door animation, current C14 and all cold AI owners continue");
 M4_REQUIRE((*square&7)==0&&dm1m4_walk(s,4,10,15,2)&&dm1m4_walk(s,4,10,17,3)&&dm1m4_walk(s,4,8,17,0)&&dm1m4_portal(s,0,50,7,19),"ordinary west corridor and real north portal reach the original Mirror floor");
 M4_REQUIRE(chain_has(s,4,7,19,0x2895)&&dm1cavern_owners(s,0x2895)==1&&dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+149*4+2)==0x00ac&&M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM)!=M11_GAME_INPUT_IGNORED&&(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==0x2895&&M11_GameView_GetObjectIconIndexForThing(s,0x2895)==134&&dm1gem_store(s,fb)&&!chain_has(s,4,7,19,0x2895)&&dm1cavern_owners(s,0x2895)==1,"actual native JUNK44 Mirror of Dawn icon134 moves floor-to-hand-to-backpack without duplication");
 static const int portals[][4]={{1,62,7,14},{3,43,3,15},{2,48,5,17},{0,49,4,14},{1,42,3,20}};
 for(unsigned k=0;k<sizeof(portals)/sizeof(portals[0]);k++)M4_REQUIRE(dm1m4_portal(s,portals[k][0],portals[k][1],portals[k][2],portals[k][3]),"DMWeb E/W/S/N/E sequence is independently confirmed by original native TP records and actual inputs");
 M4_REQUIRE(dm1m4_walk(s,4,3,22,1)&&dm1m4_walk(s,4,4,22,1)&&dm1cavern_owners(s,0x2895)==1,"genuine final teleport opens only the real western store approach with the same Mirror owner");
 return 1;
}

#endif
