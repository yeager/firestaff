/* Original-PC34 west-food continuation to Door55. Native C04 lifetimes,
 * F0407 combat, real button/C01 animation and raw/typed structural owners
 * are checked before the separate prisoner route proceeds. */
#ifndef DM1_PC34_MAP3_DOOR55_ROUTE_REAL_H
#define DM1_PC34_MAP3_DOOR55_ROUTE_REAL_H
#define P55_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Door55 route: %s map%d:%d,%d,d%d GT%u HP%u/%u/%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 0;}}while(0)

static void dm1p_frontier(const M11_GameViewState *s,int gx,int gy,int gd)
{
 fprintf(stderr,"Door55 route actual frontier goal%d,%d,d%d party%d,%d,d%d GT%u\n",gx,gy,gd,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);
 for(int h=0;h<3;h++)fprintf(stderr,"Door55 route hero%d HP%u/%u mana%u/%u stamina%u/%u food%d water%d cell%d dir%d wounds%u C75count%u\n",h,s->world.party.champions[h].hp.current,s->world.party.champions[h].hp.maximum,s->world.party.champions[h].mana.current,s->world.party.champions[h].mana.maximum,s->world.party.champions[h].stamina.current,s->world.party.champions[h].stamina.maximum,s->world.party.champions[h].food,s->world.party.champions[h].water,s->world.party.champions[h].cell,s->world.party.champions[h].direction,s->world.party.champions[h].wounds,s->world.lifecycle.champions[h].poisonEventCount);
 for(int gi=0;gi<s->world.things->groupCount;gi++)if(s->world.things->groups[gi].health[0]) {
  int x,y;unsigned cells;
  if(locate_group(s,gi,&x,&y,&cells)==3&&abs(x-s->world.party.mapX)+abs(y-s->world.party.mapY)<=8) {
   const struct DungeonGroup_Compat *g=&s->world.things->groups[gi];
   const unsigned char *r=s->world.things->rawThingData[THING_TYPE_GROUP]+gi*16;
   fprintf(stderr,"Door55 route actualC04%d type%d pose%d,%d rawCount%u active%d HP%u/%u/%u/%u cells%02x owners%d rawNext%04x typedNext%04x\n",gi,g->creatureType,x,y,(dm1topaz_word(r+14)>>5)&3,g->count+1,g->health[0],g->health[1],g->health[2],g->health[3],cells,key_owner_count(s,(unsigned short)(0x1000|gi)),dm1topaz_word(r),g->next);
  }
 }
}
static int dm1p_chain(M11_GameViewState *s,int x,int y,unsigned short head)
{
 static const int size[16]={4,6,4,8,16,4,4,4,4,8,4,0,0,0,8,4};
 unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,3,x,y);int guard=0;
 P55_REQUIRE(t==head,"native compact chain preserves the actual C00 structural door head");
 while(t!=THING_ENDOFLIST) {
  int kind=THING_GET_TYPE(t),i=THING_GET_INDEX(t);unsigned short typed;
  P55_REQUIRE(t!=THING_NONE&&guard++<128&&size[kind]>0&&i<s->world.things->thingCounts[kind]&&s->world.things->rawThingData[kind]&&dm1cavern_typed_next(s->world.things,t,&typed)&&dm1cavern_owners(s,t)==1,"each real door-chain member has one bounded native/decoded physical lifetime");
  P55_REQUIRE(dm1topaz_word(s->world.things->rawThingData[kind]+i*size[kind])==typed&&F0512_DUNGEON_GetThingNext_Compat(s->world.things,t)==typed,"raw and independently decoded pool Next agree for every actual chain member");
  t=typed;
 }
 return 1;
}
static int dm1p_timers(const M11_GameViewState *s,int x,int y,uint32_t due)
{
 int n=0;
 for(int j=0;j<s->world.timeline.count;j++) {
  const struct TimelineEvent_Compat *e=&s->world.timeline.events[j];
  if(e->kind==TIMELINE_EVENT_DOOR_ANIMATE&&e->mapIndex==3&&e->mapX==x&&e->mapY==y&&(due==UINT32_MAX||e->fireAtTick==due))++n;
 }
 return n;
}
static int dm1p_button(M11_GameViewState *s,unsigned char *fb)
{
 const int x=5,y=24,index=55;
 unsigned char *r=s->world.things->rawThingData[THING_TYPE_DOOR]+index*4;
 P55_REQUIRE(pose(s,3,5,25,0)&&dm1wt_poison(s)&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&dm1p_chain(s,x,y,0x0037)&&dm1topaz_word(r+2)==0x0063&&s->world.things->doors[index].button&&(dm1m3_square(s,x,y)&7)==4&&dm1p_timers(s,x,y,UINT32_MAX)==0,"actual closed Door55 has its original button/property word, structural owner and no invented pending door command");
 uint32_t click=s->world.gameTick;
 P55_REQUIRE(dm1heal_click(s,fb,167,81)&&s->world.gameTick==click+1&&dm1p_timers(s,x,y,click+1)==1&&dm1topaz_word(r+2)==0x0063&&dm1p_chain(s,x,y,0x0037),"real C080 button ends one source input phase and queues the actual C01 door-animation owner at commandT+1 without changing door properties");
 for(int tick=0;tick<64&&((dm1m3_square(s,x,y)&7)!=0||dm1p_timers(s,x,y,UINT32_MAX));tick++)
  P55_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"only actual live frames resolve the genuine Door55 animation and all NPC/poison consequences");
 P55_REQUIRE((dm1m3_square(s,x,y)&7)==0&&dm1p_timers(s,x,y,UINT32_MAX)==0&&dm1topaz_word(r+2)==0x0063&&dm1p_chain(s,x,y,0x0037),"Door55 truly opens and retires its complete door timer while preserving native properties and current topology");
 fprintf(stderr,"Door55 route actual button commandT%u openPost%u state%d C01none\n",click,s->world.gameTick,dm1m3_square(s,x,y)&7);
 return 1;
}
/* Native C003 plate121 -> C05 generator118 -> first-free F0185 C04.
 * Observation wraps the existing real gate phases without adding a tick. */
static int dm1p_generator_index=-1,dm1p_generator_armed,dm1p_generator_proved;
static uint32_t dm1p_generator_due;
static int dm1p_observe_generator(M11_GameViewState *s)
{
 if(!dm1p_generator_armed||dm1p_generator_proved)return 1;
 int queued=0;for(int q=0;q<s->world.timeline.count;q++){const struct TimelineEvent_Compat *e=&s->world.timeline.events[q];queued+=e->kind==TIMELINE_EVENT_SQUARE_STATE&&e->mapIndex==3&&e->mapX==4&&e->mapY==23&&e->aux0==5&&e->aux1==0&&e->cell==0&&e->fireAtTick==dm1p_generator_due;}
 if(queued)return 1;
 int gi=dm1p_generator_index,x,y;unsigned cells;
 const struct DungeonGroup_Compat *g=&s->world.things->groups[gi];const unsigned char *r=s->world.things->rawThingData[4]+gi*16;
 P55_REQUIRE(s->world.gameTick==dm1p_generator_due+1&&g->creatureType==15&&g->count==1&&((dm1topaz_word(r+14)>>5)&3)==1&&g->health[0]>0&&g->health[1]>0&&!g->health[2]&&!g->health[3]&&g->slot==THING_ENDOFLIST&&locate_group(s,gi,&x,&y,&cells)==3&&x==4&&y==23&&dm1m3_live(s,gi),"actual plate121 C05 creates the previously first-free native two-Worm lifetime on generator118's real square");
 int active=0,events=0;for(int a=0;a<s->world.creatureAICount;a++)active+=s->world.creatureAI[a].reserved0==gi&&s->world.creatureAI[a].groupMapIndex==3&&s->world.creatureAI[a].groupMapX==4&&s->world.creatureAI[a].groupMapY==23;
 for(int q=0;q<s->world.timeline.count;q++){const struct TimelineEvent_Compat *e=&s->world.timeline.events[q];events+=e->kind==TIMELINE_EVENT_CREATURE_REACTION&&e->aux0==gi&&e->mapIndex==3&&e->mapX==4&&e->mapY==23&&e->aux2==37&&e->aux3==0&&e->fireAtTick==dm1p_generator_due+1;}
 P55_REQUIRE(active==1&&events==1,"the new generated lifetime owns one real ACTIVE_GROUP and F0180 C37 at spawnT+1");
 dm1p_generator_proved=1;fprintf(stderr,"Door55 native generator118 C05due%u firstFreeC04%d birthPost%u count1 active2 HP%u/%u owner1 AI1 C37due%u\n",dm1p_generator_due,gi,s->world.gameTick,g->health[0],g->health[1],dm1p_generator_due+1);return 1;
}
static int dm1p_walk(M11_GameViewState *s,unsigned char *fb,int x,int y,int d)
{
 fprintf(stderr,"Door55 trace enter goal%d,%d,d%d party%d,%d,d%d T%u\n",x,y,d,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);
 for(int step=0;step<512&&!pose(s,3,x,y,d);step++) {
  for(int wait=0;wait<64&&dm1p_generator_armed&&!dm1p_generator_proved&&(s->dm1V1MovementPipeline.disabledMovementTicks>0||s->dm1V1MovementPipeline.projectileDisabledMovementTicks>0);wait++)P55_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1p_observe_generator(s)&&dm1wt_poison(s),"ordinary gate phases retain the actual C05-to-native-birth receipt");
  P55_REQUIRE(!dm1p_generator_armed||dm1p_generator_proved||(s->dm1V1MovementPipeline.disabledMovementTicks==0&&s->dm1V1MovementPipeline.projectileDisabledMovementTicks==0),"the observed generator gate wait remains finitely bounded");
  P55_REQUIRE(dm1cavern_wait_step_gate(s)&&dm1wt_poison(s),"real movement gates expire before fresh source-owner planning; all three real champions, raw C75 and native C14 owners survive the actual route");
  if(dm1m3_walk_one(s,x,y,d,0)) {
   int firstFree=-1;if(!dm1p_generator_armed&&x==2&&y==27){P55_REQUIRE(s->world.things->sensors[121].sensorType==3&&s->world.things->sensors[121].sensorData==0&&s->world.things->sensors[121].value==1&&s->world.things->sensors[121].targetMapX==4&&s->world.things->sensors[121].targetMapY==23&&s->world.things->sensors[118].sensorType==6&&s->world.things->sensors[118].sensorData==15&&s->world.things->sensors[118].value==2,"the original native plate and two-Worm generator metadata own this source producer");firstFree=dm1west_first_free_group(s);P55_REQUIRE(firstFree>=0&&dm1cavern_owners(s,(unsigned short)(0x1000|firstFree))==0,"plate121 uses a genuinely free raw/typed C04 lifetime before its source command");}
   P55_REQUIRE(dm1m3_walk_one(s,x,y,d,1),"real collision-aware public input follows the next currently unoccupied edge");
   if(!dm1p_generator_armed&&s->world.party.mapIndex==3&&s->world.party.mapX==2&&s->world.party.mapY==27){
    dm1p_generator_index=firstFree;dm1p_generator_due=s->world.gameTick;dm1p_generator_armed=1;
    int queued=0;for(int q=0;q<s->world.timeline.count;q++){const struct TimelineEvent_Compat *e=&s->world.timeline.events[q];queued+=e->kind==TIMELINE_EVENT_SQUARE_STATE&&e->mapIndex==3&&e->mapX==4&&e->mapY==23&&e->aux0==5&&e->aux1==0&&e->cell==0&&e->fireAtTick==dm1p_generator_due;}
    P55_REQUIRE(firstFree>=0&&queued==1,"actual native party plate121 queues exactly one canonical generator118 SET at commandT+1");
   }
   P55_REQUIRE(dm1p_observe_generator(s),"the real movement phase retains first-free generator provenance");continue;
  }
  int blocker=-1,nearest=100000;
  for(int gi=0;gi<s->world.things->groupCount;gi++)if(s->world.things->groups[gi].health[0]) {
   int gx,gy;unsigned cells;
   if(locate_group(s,gi,&gx,&gy,&cells)==3){int distance=abs(gx-s->world.party.mapX)+abs(gy-s->world.party.mapY);if(distance<nearest){nearest=distance;blocker=gi;}}
  }
  if(blocker<0){dm1p_frontier(s,x,y,d);P55_REQUIRE(0,"no living source-owned group explains this genuinely blocked path; preserve the unknown frontier");}
  const struct DungeonGroup_Compat *g=&s->world.things->groups[blocker];
  const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_GROUP]+blocker*16;
  P55_REQUIRE(dm1m3_live(s,blocker)&&((dm1topaz_word(raw+14)>>5)&3)==g->count,"the actual nearby Rockpile has congruent native raw count-minus-one and a unique physical owner; no stale C04 index is assumed");
  dm1p_frontier(s,x,y,d);
  /* Combat only when a supported family actually explains the live
   * blocker. An unrelated nearest group is never treated as the obstacle. */
  if(g->creatureType==7) {
   int fought=dm1m3_fight(s,fb,blocker,x,y,d);
   fprintf(stderr,"Door55 trace fight return%d C04%d HP%u pose%d,%d,d%d T%u\n",fought,blocker,g->health[0],s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);
   P55_REQUIRE(fought,"the genuinely observed Rockpile uses ordinary source-verified combat");
  }
  else if(g->creatureType==15)
   P55_REQUIRE(dm1wt_worm(s,fb,blocker,x,y,d),"the genuinely observed Worm uses actual melee/spell input and native C04/C14/death receipts");
  else {dm1p_frontier(s,x,y,d);P55_REQUIRE(0,"an unsupported creature family remains a preserved live blocker; do not misclassify it as a Worm or Rockpile");}
 }
 if(!pose(s,3,x,y,d)){dm1p_frontier(s,x,y,d);fprintf(stderr,"Door55 route: waypoint exhausted actual pose%d,%d,d%d goal%d,%d,d%d livePath%d nearest%d T%u\n",s->world.party.mapX,s->world.party.mapY,s->world.party.direction,x,y,d,dm1m3_walk_one(s,x,y,d,0),dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY),s->world.gameTick);}
 int reached=pose(s,3,x,y,d);fprintf(stderr,"Door55 trace exit reached%d goal%d,%d,d%d party%d,%d,d%d T%u\n",reached,x,y,d,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);return reached;
}
static int dm1_pc34_map3_door55_route_real(M11_GameViewState *s,unsigned char *fb)
{
 dm1p_generator_index=-1;dm1p_generator_armed=dm1p_generator_proved=0;
 P55_REQUIRE(pose(s,3,6,18,0)&&dm1wt_poison(s)&&dm1cavern_owners(s,0x2828)==0&&s->world.things->junks[40].next==THING_NONE&&dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+40*4)==THING_NONE,"resume only the actual published west-food checkpoint after genuine source ration retirement");
 unsigned short retained[3*CHAMPION_SLOT_COUNT];int n=0;
 for(int h=0;h<3;h++)for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++)if(s->world.party.champions[h].inventory[slot]!=THING_NONE)retained[n++]=s->world.party.champions[h].inventory[slot];
 dm1p_frontier(s,5,25,0);
 /* Optional finite recovery only at a genuinely observed separation. No
  * REST/skill/HP/mana or RNG result is supplied by the test. */
 int hurt=-1;
 for(int h=0;h<3;h++)if(s->world.party.champions[h].hp.current<s->world.party.champions[h].hp.maximum*3/4&&(hurt<0||s->world.party.champions[h].hp.current*s->world.party.champions[hurt].hp.maximum<s->world.party.champions[hurt].hp.current*s->world.party.champions[h].hp.maximum))hurt=h;
 if(hurt>=0&&dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY)>=4) {
  if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")&&hurt==1&&
     s->world.party.champions[1].mana.current<4)
   for(int dose=0;dose<2&&s->world.party.champions[1].hp.current<s->world.party.champions[1].hp.maximum*3/4&&
       dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY)>=4&&
       s->world.party.champions[2].mana.current>=4;dose++) {
    P55_REQUIRE(s->world.things->potions[21].type==20&&dm1prisoner_prepare_potion(s,fb,1),
     "WUUF pays for one real Lo Vi in the original flask at observed safe spacing");
    P55_REQUIRE(dm1cavern_drink_ready_vi(s,fb,1),
     "IAIDO drinks the finite prepared Vi before the Rockpile frontier");
   }
  if(s->world.things->potions[21].type==20&&s->world.party.champions[1].mana.current>=4)P55_REQUIRE(dm1cavern_brew_ready_vi(s,fb),"actual finite priest mana brews the genuinely carried flask at observed safe spacing");
  if(s->world.things->potions[21].type==14)P55_REQUIRE(dm1cavern_drink_ready_vi(s,fb,hurt),"actual recipient mouth uses the prepared Vi for exact source HP and original empty-flask ownership");
 }
 /* C9 at7,18 is a real imaginary wall; F0702, not an ad hoc bitmask,
  * admits it. Static waypoints never remove current NPC occupancy. */
 static const int route[][3]={{7,18,1},{8,18,2},{8,21,3},{7,21,2},{7,27,3},{6,27,2},{6,31,3},{2,31,0},{2,30,3},{1,30,0},{1,29,3},{0,29,0},{0,27,1},{2,27,2},{2,28,1},{4,28,0},{4,26,1},{5,26,0},{5,25,0}};
 for(unsigned j=0;j<sizeof(route)/sizeof(route[0]);j++){fprintf(stderr,"Door55 trace waypoint%u\n",j);if(!dm1p_walk(s,fb,route[j][0],route[j][1],route[j][2])){dm1p_frontier(s,route[j][0],route[j][1],route[j][2]);return 0;}}
 P55_REQUIRE(dm1p_generator_proved&&dm1p_button(s,fb)&&dm1wt_poison(s),"actual Door55 button, live animation and exact owner cleanup complete this verified checkpoint");
 for(int j=0;j<n;j++)P55_REQUIRE(dm1cavern_owners(s,retained[j])==1,"ordinary recovery, movement and combat retain every pre-existing carried owner");
 P55_REQUIRE(dm1cavern_owners(s,0x287c)==1&&dm1cavern_owners(s,0x28fe)==1&&dm1cavern_owners(s,0x143d)==1&&chain_has(s,2,17,4,0x1462),"Gold, Ra, Teowand and the real original Time weight remain source-owned without any new key consumption");
 dm1p_frontier(s,5,25,0);
 fprintf(stderr,"Door55 route actual bounded endpoint5,25N GT%u HP%u/%u/%u (no prisoner or map4 claim)\n",s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
 return 1;
}
#undef P55_REQUIRE
#endif
