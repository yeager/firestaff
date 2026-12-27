/* Natural Room Of The Gem. MOVESENS.C F0276/F0272 owns genuine C001
 * HOLD/revert weight transitions; TIMELINE.C F0243/F0267 owns scope0
 * object transport. CLIKVIEW.C F0375:243-285 and CHAMPION.C F0328/F0329
 * own the ordinary leader-hand throw back across the actual pit. */
#ifndef DM1_PC34_MAP2_ROOM_OF_GEM_ROUTE_REAL_H
#define DM1_PC34_MAP2_ROOM_OF_GEM_ROUTE_REAL_H
#define GEM_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Room Of The Gem: %s at %d:(%d,%d,d%d) tick%u HP%u/%u/%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 0;}}while(0)
static unsigned char dm1gem_unused_junk[1024],dm1gem_reused_junk[1024];
static int dm1gem_projectile_events(const M11_GameViewState *s,int projectile)
{
 int n=0,native=F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline);
 int rows=native?F0720c_TIMELINE_GetCapacity_Compat(&s->world.timeline):s->world.timeline.count;
 for(int i=0;i<rows;i++) {
  struct TimelineEvent_Compat payload;struct DM1_Event_V1 source;
  if(native) {if(!F0731_TIMELINE_NativeSlotLookup_Compat(&s->world.timeline,i,&source,&payload))continue;}
  else payload=s->world.timeline.events[i];
  n+=payload.kind==TIMELINE_EVENT_PROJECTILE_MOVE&&payload.aux0==projectile;
 }
 return n;
}
static unsigned char dm1gem_reused_payload[1024][2],dm1gem_unused_payload[1024][2];
static int dm1gem_rockpile_counts[1024];
static int dm1gem_census_ready;
/* GROUP.C F0186:550-640 uses original G0249: one mandatory and one
 * random Boulder per actual Rockpile death, allocating F0166 records. */
static int dm1gem_loot(M11_GameViewState *s,int group,int beforeCount,int afterCount)
{
 (void)beforeCount;(void)afterCount;
 if(!dm1gem_census_ready)return 1;
 int boulders=0,deaths=0;
 /* AI and projectile phases can kill a Rockpile during approach or
  * retreat, before the next direct attack's beforeCount is captured. */
 for(int i=0;i<s->world.things->groupCount;i++) {
  const struct DungeonGroup_Compat *g=&s->world.things->groups[i];
  if(g->creatureType!=7)continue;
  int count=g->health[0]?g->count+1:0;
  GEM_REQUIRE(count<=dm1gem_rockpile_counts[i],"original Rockpile population never increases during the Gem route");
  deaths+=dm1gem_rockpile_counts[i]-count;dm1gem_rockpile_counts[i]=count;
 }
 if(!deaths)return 1;
 for(int i=0;i<s->world.things->junkCount-3;i++) {
  const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_JUNK]+i*4;
  /* F0349 also frees actual food records after the initial census. */
  if((!dm1gem_unused_junk[i]&&!dm1cavern_consumed_food[i])||
     dm1gem_reused_junk[i]||dm1topaz_word(raw)==THING_NONE||
     dm1topaz_word(raw+2)!=25)continue;
  unsigned short t=(unsigned short)(0x2800|i);int floors=0,fx=-1,fy=-1;
  for(int x=0;x<32;x++)for(int y=0;y<32;y++)if(chain_has(s,2,x,y,t)){++floors;fx=x;fy=y;}
  GEM_REQUIRE(s->world.things->junks[i].type==25&&dm1topaz_word(raw+2)==25&&
   dm1topaz_word(raw)==s->world.things->junks[i].next&&dm1cavern_owners(s,t)==1&&floors==1,
   "genuine Rockpile death allocates each new Boulder from an actually free native record into one matching raw/typed physical floor owner");
  ++boulders;
  dm1gem_reused_junk[i]=1;memcpy(dm1gem_reused_payload[i],raw+2,2);
  fprintf(stderr,"actual Gem source F0186 birth slot%04x freePayload%04x->0019 Boulder group%d deaths%d floor%d,%d rawNext%04x owners1 tick%u\n",
   t,dm1topaz_word(dm1gem_unused_payload[i]),group,deaths,fx,fy,dm1topaz_word(raw),s->world.gameTick);
 }
 GEM_REQUIRE(boulders>=deaths&&boulders<=2*deaths,"actual source Rockpile deaths yield one or two new native Boulders each without staging loot");
 return 1;
}
static int dm1gem_retired_lifetime(M11_GameViewState *s,unsigned short t)
{
 int index=THING_GET_INDEX(t);
 if(dm1gem_reused_junk[index])return dm1cavern_owners(s,t)==1&&s->world.things->junks[index].type==25&&
  memcmp(dm1gem_reused_payload[index],s->world.things->rawThingData[THING_TYPE_JUNK]+index*4+2,2)==0&&
  dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+index*4)==s->world.things->junks[index].next;
 return dm1cavern_owners(s,t)==0&&s->world.things->junks[index].next==THING_NONE&&
  dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+index*4)==THING_NONE;
}
/* A consumed Gold slot can already have been reused by a real Screamer drop
 * on the preceding Copper route. first_descent records that successor's
 * original payload when ordinary floor pickup admits it. This keeps the Gem
 * oracle attached to lifetimes rather than assuming a source free-list slot
 * stays vacant across later creature deaths. */
static int dm1gem_screamer_ration_successor(M11_GameViewState *s,unsigned short t)
{
 int index=THING_GET_INDEX(t);
 for(int i=0;i<dm1iron_screamer_food_count;i++) {
  if((dm1iron_screamer_food_things[i]&0x3fff)!=(t&0x3fff))continue;
  const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_JUNK]+index*4;
  if(dm1cavern_consumed_food[index])return dm1gem_retired_lifetime(s,t);
  return s->world.things->junks[index].type==33&&dm1cavern_owners(s,t)==1&&
   dm1topaz_word(raw)==s->world.things->junks[index].next&&
   memcmp(dm1iron_screamer_food_payload[i],raw+2,2)==0;
 }
 return 0;
}
/* IO.C F0070 rotates a dragged champion into the chosen party-relative
 * cell through actual icon input. Apply this after genuine combat turns. */
static int dm1gem_place_formation(M11_GameViewState *s,unsigned char *fb)
{
 static const int heroes[3]={1,2,0};
 int protectWuuf=s->world.party.champions[2].hp.current*s->world.party.champions[0].hp.maximum<
  s->world.party.champions[0].hp.current*s->world.party.champions[2].hp.maximum;
 int targets[3]={1,protectWuuf?3:0,protectWuuf?0:3};
 if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")) {
  /* IAIDO takes the front cell; both finite-resource casters stay behind. */
  targets[0]=1;targets[1]=2;targets[2]=3;
  /* The southern Cavern's large Trolin group can repeatedly strike
   * IAIDO's sole front cell. Put CHANI in the other front cell so
   * ordinary source targeting distributes attacks across two champions. */
  if(s->world.party.mapIndex==2&&
     ((s->world.party.mapX>=16&&s->world.party.mapY>=25)||
      (s->world.party.mapX>=25&&s->world.party.mapY<=15))){
   targets[1]=3;targets[2]=0;
  }
  /* Split front-cell attacks during the southwest Rockpile approach. */
  if(s->world.party.mapIndex==3&&s->world.party.mapX<=8&&s->world.party.mapY>=21) {
   targets[1]=3;targets[2]=0;
  }
 }
 for(int step=0;step<3;step++) {
  int hero=heroes[step],target=targets[step],source=(s->world.party.champions[hero].cell+4-s->world.party.direction)&3;
  if(source==target)continue;
  CsbV1F0070ChampionFormationStatePc34 projected;CsbV1F0070ChampionFormationReceiptPc34 receipt;
  memset(&projected,0,sizeof(projected));projected.champion_count=s->world.party.championCount;projected.party_direction=s->world.party.direction;
  for(int i=0;i<3;i++){projected.cell[i]=s->world.party.champions[i].cell;projected.direction[i]=s->world.party.champions[i].direction;}
  GEM_REQUIRE(csb_v1_f0070_champion_formation_click_pc34(&projected,source,&receipt)&&receipt.picked_up&&
   csb_v1_f0070_champion_formation_click_pc34(&projected,target,&receipt)&&receipt.released,
   "independent source F0070 predicts the actual chosen move or occupied-cell swap");
  int sx,sy,sw,sh,tx,ty,tw,th;
  GEM_REQUIRE(M11_GameView_GetV1ChampionIconZone(source,&sx,&sy,&sw,&sh)&&M11_GameView_GetV1ChampionIconZone(target,&tx,&ty,&tw,&th),
   "genuine source champion icons expose their visible pointer rectangles");
  (void)M11_GameView_HandlePointerMove(s,sx+sw/2,sy+sh/2);
  if(M11_GameView_UsesDm1SourceCommandQueue(s))
   for(int guard=0;guard<64&&s->dm1V1MovementPipeline.commandQueue.count;guard++)
    (void)M11_GameView_PollDm1SourceCommands(s);
  M11_GameView_Draw(s,fb,320,200);uint32_t tick=s->world.gameTick,rng=s->world.masterRng.seed;
  unsigned short held=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
  GEM_REQUIRE(held==THING_NONE&&M11_GameView_HandlePointerButton(s,sx+sw/2,sy+sh/2,M11_DM1_MOUSE_MASK_LEFT)!=M11_GAME_INPUT_IGNORED&&
   s->dm1HeldChampionIconOrdinal==(unsigned)source+1&&M11_GameView_HandlePointerMove(s,tx+tw/2,ty+th/2)!=M11_GAME_INPUT_IGNORED&&
   M11_GameView_HandlePointerButtonRelease(s,tx+tw/2,ty+th/2,M11_DM1_MOUSE_MASK_LEFT)!=M11_GAME_INPUT_IGNORED&&
   s->dm1HeldChampionIconOrdinal==0&&s->world.gameTick==tick&&s->world.masterRng.seed==rng&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==held,
   "real formation drag preserves GT/RNG and the empty object cursor before any subsequent redraw");
  for(int i=0;i<3;i++)GEM_REQUIRE(s->world.party.champions[i].cell==projected.cell[i]&&s->world.party.champions[i].direction==projected.direction[i],
   "actual tactical cells and individual directions exactly match independent source F0070 without direct state writes");
  (void)M11_GameView_HandlePointerMove(s,225,32);
 }
 GEM_REQUIRE(((s->world.party.champions[0].cell+4-s->world.party.direction)&3)==targets[2]&&
  ((s->world.party.champions[1].cell+4-s->world.party.direction)&3)==targets[0]&&((s->world.party.champions[2].cell+4-s->world.party.direction)&3)==targets[1],
  "genuine pointer input keeps the Katana fighter front and protects the actually more wounded caster behind the healthier one");
 return 1;
}
static int dm1gem_formation(M11_GameViewState *s,unsigned char *fb)
{
 GEM_REQUIRE(dm1gem_place_formation(s,fb),"ordinary source formation protects the wounded caster");
 return 1;
}
static int dm1gem_snapshot_free_junk(M11_GameViewState *s)
{
 GEM_REQUIRE(s->world.things->junkCount>=3&&s->world.things->junkCount<=1024,"source fixed-possession census stays inside the actual bounded JUNK pool");
 memset(dm1gem_unused_junk,0,sizeof(dm1gem_unused_junk));
 memset(dm1gem_reused_junk,0,sizeof(dm1gem_reused_junk));
 GEM_REQUIRE(s->world.things->groupCount<=1024,"native group pool fits the bounded Rockpile census");
 for(int i=0;i<s->world.things->groupCount;i++) {
  const struct DungeonGroup_Compat *g=&s->world.things->groups[i];
  dm1gem_rockpile_counts[i]=g->health[0]?g->count+1:0;
 }
 for(int i=0;i<s->world.things->junkCount-3;i++) {
  const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_JUNK]+i*4;
  dm1gem_unused_junk[i]=dm1topaz_word(raw)==THING_NONE&&s->world.things->junks[i].next==THING_NONE;
  memcpy(dm1gem_unused_payload[i],raw+2,2);
 }
 dm1gem_census_ready=1;
 return 1;
}
static int dm1gem_raw_sensor(const M11_GameViewState *s,int i,unsigned a,unsigned b,unsigned c,unsigned d)
{
 const unsigned char *r=s->world.things->rawThingData[THING_TYPE_SENSOR]+i*8;
 return dm1topaz_word(r)==a&&dm1topaz_word(r+2)==b&&dm1topaz_word(r+4)==c&&dm1topaz_word(r+6)==d;
}
static int dm1gem_wall_click(M11_GameViewState *s,unsigned char *fb)
{
 int x,y,w,h;M11_GameView_Draw(s,fb,320,200);
 GEM_REQUIRE(M11_GameView_GetD1CWallOrnamentZone(s,&x,&y,&w,&h),"real source D1C wall ornament exposes its rendered click rectangle");
 return dm1heal_click(s,fb,x+w/2,33+y+h/2);
}
static int dm1gem_store(M11_GameViewState *s,unsigned char *fb)
{
 unsigned short item=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
 for(int hero=1;hero<4;hero++) {
  int actual=hero%3;
  for(int slot=CHAMPION_SLOT_BACKPACK_1;slot<=CHAMPION_SLOT_BACKPACK_17;slot++) {
   if(slot==CHAMPION_SLOT_HAND_LEFT||slot==CHAMPION_SLOT_HAND_RIGHT||s->world.party.champions[actual].inventory[slot]!=THING_NONE)continue;
   GEM_REQUIRE(item!=THING_NONE&&dm1heal_open_inventory(s,fb,actual)&&dm1heal_click_slot(s,fb,slot)&&
    s->world.party.champions[actual].inventory[slot]==item&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
    dm1heal_close_inventory(s,fb,actual)&&dm1cavern_owners(s,item)==1,
    "ordinary inventory UI stows the real cursor item into a genuinely empty carried backpack slot");
   return 1;
  }
 }
 GEM_REQUIRE(0,"real party has an empty backpack slot before collecting another physical item");
}
static unsigned short dm1gem_supply_items[16];
static unsigned char dm1gem_supply_payload[16][2];
static int dm1gem_supply_count;
static int dm1gem_collect_rations(M11_GameViewState *s,unsigned char *fb,int x,int y,unsigned short food)
{
 GEM_REQUIRE(dm1cavern_walk(s,fb,x,y,0)&&dm1cavern_owners(s,food)==1&&chain_has(s,2,x,y,food)&&
  dm1_inventory_food_amount_from_icon_pc34(M11_GameView_GetObjectIconIndexForThing(s,food))>0,
  "ordinary movement reaches a genuinely edible original Matrix ration with one actual floor owner");
 unsigned short members[8],t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,2,x,y);int count=0;
 for(int guard=0;t!=THING_NONE&&t!=THING_ENDOFLIST;guard++,t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t)) {
  GEM_REQUIRE(guard<32&&THING_GET_TYPE(t)!=THING_TYPE_SENSOR&&THING_GET_TYPE(t)!=THING_TYPE_GROUP,
   "Matrix food collection never removes an old sensor/HOLD weight or acts on a living-group floor");
  if(THING_GET_TYPE(t)>=THING_TYPE_WEAPON&&THING_GET_TYPE(t)<=THING_TYPE_JUNK) {
   GEM_REQUIRE(count<8&&dm1cavern_owners(s,t)==1,"the actual original ration pile has bounded uniquely owned physical items");members[count++]=t;
  }
 }
 for(int item=0;item<count;item++) {
  GEM_REQUIRE(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM)!=M11_GAME_INPUT_IGNORED,
   "ordinary floor pickup retrieves a real item from the censused ration pile");
  unsigned short picked=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);int known=0;
  for(int i=0;i<count;i++)known|=(picked&0x3fff)==(members[i]&0x3fff);
  GEM_REQUIRE(picked!=THING_NONE&&known&&dm1gem_supply_count<16&&!chain_has(s,2,x,y,picked)&&dm1cavern_owners(s,picked)==1,
   "real floor-to-cursor transfer preserves the exact original pile identity and one owner");
  dm1gem_supply_items[dm1gem_supply_count]=picked&0x3fff;
  memcpy(dm1gem_supply_payload[dm1gem_supply_count++],s->world.things->rawThingData[THING_GET_TYPE(picked)]+THING_GET_INDEX(picked)*4+2,2);
  GEM_REQUIRE(dm1gem_store(s,fb),"preserve the picked original ration and any genuine mixed-pile equipment through ordinary UI");
  fprintf(stderr,"actual Gem Matrix supply floor%d,%d Thing%04x tick%u\n",x,y,picked,s->world.gameTick);
 }
 return 1;
}
static int dm1gem_supply(M11_GameViewState *s,unsigned char *fb)
{
 static const int outbound[][3]={{15,30,0},{15,20,3},{14,20,0},{14,17,0},{13,12,0},{13,10,3},{9,10,0}};
 GEM_REQUIRE(dm1cavern_path(s,fb,outbound,7)&&dm1gem_collect_rations(s,fb,9,10,0x2837)&&
  dm1gem_collect_rations(s,fb,7,10,0x2876),"actual reopened Matrix corridors supply genuine Bread and Cheese before extended Gem combat");
 static const int upper[][3]={{9,10,0},{9,4,3},{7,4,0},{7,2,3},{1,2,0}};
 GEM_REQUIRE(dm1cavern_path(s,fb,upper,5)&&dm1gem_collect_rations(s,fb,1,2,0x28e0),"actual northwest Matrix route obtains its original third ration");
 static const int reverse[][3]={{7,2,2},{7,4,1},{9,4,2},{9,10,1},{13,10,2},{13,12,1},{14,17,0}};
 return dm1cavern_path(s,fb,reverse,7);
}
static int dm1gem_retrieve(M11_GameViewState *s,unsigned char *fb,unsigned short wanted)
{
 for(int hero=0;hero<3;hero++)for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++) {
  unsigned short t=s->world.party.champions[hero].inventory[slot];
  if(t==THING_NONE||(t&0x3fff)!=(wanted&0x3fff))continue;
  GEM_REQUIRE(dm1cavern_owners(s,t)==1&&dm1heal_open_inventory(s,fb,hero)&&dm1heal_click_slot(s,fb,slot)&&
   DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==t&&dm1heal_close_inventory(s,fb,hero),
   "ordinary inventory UI retrieves only the genuinely owned requested item");
  return 1;
 }
 GEM_REQUIRE(0,"requested genuine carried item exists before ordinary retrieval");
}
/* Close the genuine entrance behind the reached party before the distant
 * buttonless gate is opened. REST and brewing remain live F0331/F0399 UI. */
static int dm1gem_prepare(M11_GameViewState *s,unsigned char *fb)
{
 GEM_REQUIRE(pose(s,2,19,14,1)&&dm1cavern_face(s,3)&&dm1heal_click(s,fb,167,81),
  "ordinary entrance button closes the real Gem shelter behind the reached party");
 for(int wait=0;wait<64&&(dm1central_square(s,18,14)&7)!=4;wait++)idle(s,1);
 GEM_REQUIRE((dm1central_square(s,18,14)&7)==4,"actual entrance animation reaches source closed state before REST");
 for(int round=0;round<2;round++) {
  GEM_REQUIRE(dm1cavern_feed(s,fb)&&M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&s->resting,
   "genuinely carried food and closed-door shelter permit ordinary REST");
  int ready=0;
  for(int wait=0;wait<4096&&s->resting&&!ready;wait++) {
   ready=s->world.party.champions[0].mana.current>=13&&
    s->world.party.champions[1].mana.current==s->world.party.champions[1].mana.maximum;
   for(int hero=0;hero<3;hero++)ready&=s->world.party.champions[hero].hp.current==s->world.party.champions[hero].hp.maximum&&
    !dm1cavern_nutrition_pending[hero];
   if(ready)break;
   int expected[3],check[3];unsigned next=s->world.gameTick+1;
   for(int hero=0;hero<3;hero++){check[hero]=dm1cavern_nutrition_pending[hero]&&((next&15)==0);expected[hero]=check[hero]?dm1cavern_next_rest_food(s,hero):0;}
   idle(s,1);
   GEM_REQUIRE(dm1iron_party_alive(s),"all real champions survive actual REST and any source wake-up");
   for(int hero=0;hero<3;hero++)if(check[hero]) {
    GEM_REQUIRE(s->world.party.champions[hero].food==expected[hero],"following native F0331 consumes exact newly eaten food rather than stale lifecycle nutrition");
    dm1cavern_nutrition_pending[hero]=0;
   }
  }
  if(s->resting)GEM_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&!s->resting,
   "ordinary wake returns the actually recovered party to control");
  GEM_REQUIRE(ready&&dm1cavern_brew_ready_vi(s,fb),"actual closed-room rest recovers observed resources and prepares a real carried Vi dose");
 }
 fprintf(stderr,"actual Gem sheltered preparation tick%u HP%u/%u/%u mana%u/%u/%u food%d/%d/%d water%d/%d/%d\n",s->world.gameTick,
  s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,
  s->world.party.champions[0].mana.current,s->world.party.champions[1].mana.current,s->world.party.champions[2].mana.current,
  s->world.party.champions[0].food,s->world.party.champions[1].food,s->world.party.champions[2].food,
  s->world.party.champions[0].water,s->world.party.champions[1].water,s->world.party.champions[2].water);
 return dm1cavern_face(s,1);
}
static int dm1_pc34_map2_room_of_gem_route_real(M11_GameViewState *s,unsigned char *fb)
{
 GEM_REQUIRE(pose(s,2,24,30,1)&&dm1iron_party_alive(s)&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,
  "resume the authenticated second Gold exit with the real living party and empty cursor");
 dm1cavern_tactical_formation=dm1gem_formation;
 dm1cavern_tactical_fast_commands=1;
 dm1cavern_tactical_loot=dm1gem_loot;
 unsigned short katana=s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND];
 unsigned short carriedAtStart[3*CHAMPION_SLOT_COUNT];int carriedCount=0;
 for(int hero=0;hero<3;hero++)for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++) {
  unsigned short t=s->world.party.champions[hero].inventory[slot];if(t==THING_NONE)continue;
  GEM_REQUIRE(carriedCount<3*CHAMPION_SLOT_COUNT&&dm1cavern_owners(s,t)==1,"all actually carried original gear begins with one genuine physical inventory owner");
  carriedAtStart[carriedCount++]=t;
 }

 static const unsigned short retained[]={0x2401,0x28d2,0x28d1,0x1c05,0x1c04,0x2819,0x2818,0x1872,0x1871,0x1446,0x28d4,0x2015,0x28da};
 for(unsigned i=0;i<sizeof(retained)/sizeof(retained[0]);i++) {
  unsigned short t=retained[i];int eaten=THING_GET_TYPE(t)==THING_TYPE_JUNK&&dm1cavern_consumed_food[THING_GET_INDEX(t)];
  GEM_REQUIRE(dm1cavern_owners(s,t)==(eaten?0:1),"resume with every still-owned original chest, content, equipment, possession and flask lifetime preserved");
 }
 static const unsigned short previousGold[]={0x280d,0x281c};
 for(int i=0;i<2;i++) {
  unsigned short t=previousGold[i];int index=THING_GET_INDEX(t);
  const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_JUNK]+index*4;
  if(!dm1gem_retired_lifetime(s,t)&&!dm1gem_screamer_ration_successor(s,t))
   fprintf(stderr,"Gem prior Gold audit %04x owners%d rawNext%04x rawPayload%04x typedNext%04x type%d food%d gemReuse%d\n",
    t,dm1cavern_owners(s,t),dm1topaz_word(raw),dm1topaz_word(raw+2),
    s->world.things->junks[index].next,s->world.things->junks[index].type,
    dm1cavern_consumed_food[index],dm1gem_reused_junk[index]);
  GEM_REQUIRE(dm1gem_retired_lifetime(s,t)||dm1gem_screamer_ration_successor(s,t),
   "each preceding Gold lifetime is retired or replaced by its exact source-proven Screamer ration owner");
 }
 GEM_REQUIRE(dm1gem_snapshot_free_junk(s),"capture free native records once before Gem route allocations");
 unsigned char previousLocks[2][8],previousDoors[2][4];
 for(int i=0;i<2;i++){memcpy(previousLocks[i],s->world.things->rawThingData[THING_TYPE_SENSOR]+(11+i)*8,8);memcpy(previousDoors[i],s->world.things->rawThingData[THING_TYPE_DOOR]+(29+i)*4,4);}
 unsigned char lock13[8],door31[4];memcpy(lock13,s->world.things->rawThingData[THING_TYPE_SENSOR]+13*8,8);
 memcpy(door31,s->world.things->rawThingData[THING_TYPE_DOOR]+31*4,4);
 GEM_REQUIRE(dm1gem_supply(s,fb),"physically collect original Matrix rations before the next prolonged branch");
 static const int approach[][3]={{17,14,1}};
 GEM_REQUIRE(dm1cavern_path(s,fb,approach,1)&&dm1cavern_button(s,fb,18,14,25,0x60)&&dm1cavern_walk(s,fb,19,14,1),
  "return through the real central corridors and open the original Gem entrance button");
 GEM_REQUIRE(dm1gem_prepare(s,fb),"prepare actual carried healing and resources inside the genuine closed Gem entrance");
 const struct DungeonTeleporter_Compat originalTp=s->world.things->teleporters[31];
 unsigned char tpPayload[4],padPayload[6];unsigned char *tpRaw=s->world.things->rawThingData[THING_TYPE_TELEPORTER]+31*6;
 unsigned char *padRaw=s->world.things->rawThingData[THING_TYPE_SENSOR]+96*8;
 memcpy(tpPayload,tpRaw+2,4);memcpy(padPayload,padRaw+2,6);
 GEM_REQUIRE(dm1central_square(s,20,14)==0xb0&&chain_has(s,2,20,14,0x041f)&&chain_has(s,2,20,14,0x0c60)&&
  originalTp.scope==0&&originalTp.targetMapIndex==2&&originalTp.targetMapX==20&&originalTp.targetMapY==12&&
  !originalTp.rotation&&!originalTp.absoluteRotation&&dm1gem_raw_sensor(s,96,0xfffe,0x0001,0x10f8,0x6d00)&&
  (dm1central_square(s,20,13)&8)&&s->world.things->sensors[96].effect==3&&s->world.things->sensors[96].revertEffect,
  "unchanged scope0 TP31 and exact inverted HOLD96 own the originally open pit");
 /* This weapon was genuinely recovered from Screamer154's mixed death pile,
  * never fabricated, taken from an old HOLD pad, or substituted for a key. */
 unsigned short weight=0x1462;unsigned char weightPayload[2];
 GEM_REQUIRE(dm1gem_retrieve(s,fb,weight),"retrieve the actual carried ordinary mixed-pile weapon for the weight puzzle");
 unsigned char *weightRaw=s->world.things->rawThingData[THING_TYPE_WEAPON]+THING_GET_INDEX(weight)*4;
 memcpy(weightPayload,weightRaw+2,2);
 uint32_t tick=s->world.gameTick;
 GEM_REQUIRE(dm1matrix_events(s,20,13,1,tick+1)==0&&dm1heal_click(s,fb,120,133)&&s->world.gameTick==tick+1&&
  DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&chain_has(s,2,20,14,weight)&&dm1cavern_owners(s,weight)==1&&
  dm1topaz_word(weightRaw)==s->world.things->weapons[THING_GET_INDEX(weight)].next&&memcmp(weightPayload,weightRaw+2,2)==0&&
  memcmp(padPayload,padRaw+2,6)==0&&dm1matrix_events(s,20,13,1,tick+1)==1,
  "real front-floor drop supplies one raw/typed weight and queues exact delay1 inverted HOLD CLEAR");
 idle(s,2);
 GEM_REQUIRE(!(dm1central_square(s,20,13)&8)&&dm1cavern_walk(s,fb,20,14,0)&&pose(s,2,20,14,0)&&
  chain_has(s,2,20,14,weight)&&dm1cavern_owners(s,weight)==1&&dm1cavern_walk(s,fb,20,12,1)&&dm1cavern_walk(s,fb,21,12,0),
  "actual closed pit permits a genuine crossing and scope0 never teleports the party");
 GEM_REQUIRE(dm1gem_raw_sensor(s,678,0x8c63,0x0001,0x38c4,0x0010)&&dm1gem_raw_sensor(s,99,0x8c62,0x0001,0x30c0,0x7520)&&
  dm1gem_raw_sensor(s,98,0x8c61,0x0001,0x31c8,0x7520)&&dm1gem_raw_sensor(s,97,0xfffe,0x0001,0xb1c0,0x65a0)&&
  F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,2,21,11)==0x8ea6&&
  (dm1central_square(s,22,12)&7)==4&&!s->world.things->doors[46].button,
  "original local678 and all three cell2 remote sensors own timed TP SET/CLEAR and buttonless Door46");
 unsigned char switchExpected[4][8];static const int ids[]={678,99,98,97};
 for(int i=0;i<4;i++)memcpy(switchExpected[i],s->world.things->rawThingData[THING_TYPE_SENSOR]+ids[i]*8,8);
 switchExpected[0][0]=0xfe;switchExpected[0][1]=0xff;switchExpected[0][2]&=0x80;
 switchExpected[3][0]=0xa6;switchExpected[3][1]=0x8e;
 unsigned long xp[3][CHAMPION_SKILL_COUNT];for(int hero=0;hero<3;hero++)memcpy(xp[hero],s->world.party.champions[hero].skillExperience,sizeof(xp[hero]));
 tick=s->world.gameTick;
 GEM_REQUIRE(dm1gem_wall_click(s,fb)&&s->world.gameTick==tick+1&&dm1matrix_events(s,20,14,0,tick+1)==1&&
  dm1matrix_events(s,20,14,1,tick+3)==1&&dm1matrix_events(s,22,12,0,tick+3)==1,
  "one genuine switch click queues all three exact remote effects and source delays");
 GEM_REQUIRE(F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,2,21,11)==0x8c63&&
  s->world.things->sensors[678].sensorType==0&&s->world.things->sensors[678].localMultiple==1,
  "source OnceOnly disables678 and localMultiple1 rotates behind the three remaining remote owners");
 for(int i=0;i<4;i++)GEM_REQUIRE(memcmp(switchExpected[i],s->world.things->rawThingData[THING_TYPE_SENSOR]+ids[i]*8,8)==0,
  "all four switch raw links and payloads match the exact source rotation without other mutation");
 for(int hero=0;hero<3;hero++)GEM_REQUIRE(memcmp(xp[hero],s->world.party.champions[hero].skillExperience,sizeof(xp[hero]))==0,
  "localMultiple1 is source CLEAR rotation and grants no C10 Steal experience");
 int transportSounds=0,transportSourceSounds=0;
 for(int wait=0;wait<3&&!chain_has(s,2,20,12,weight);wait++) {
  idle(s,1);
  for(int event=0;event<s->lastTickResult.emissionCount;event++) {
   const struct TickEmission_Compat *e=&s->lastTickResult.emissions[event];
   if(e->kind==EMIT_SOUND_REQUEST&&e->payload[0]==DM1_SND_SWITCH) { ++transportSounds;transportSourceSounds+=e->payload[1]==20&&e->payload[2]==14&&e->payload[3]==2; }
  }
 }
 fprintf(stderr,"actual Gem timed weight audible96 sourceSwitchReceipts%d sourceCoordinates%d tick%u audioEvents%d lastSound%d\n",transportSounds,transportSourceSounds,s->world.gameTick,s->audioEventCount,s->audioState.lastSoundIndex);
 GEM_REQUIRE(transportSounds==1&&transportSourceSounds==1,"source F0276 audible96 requests exactly one switch sound at20,14/map2 when timed TP removes its real weight");
 fprintf(stderr,"actual Gem timed weight tick%u->%u TP%02x pit%02x floor20,14%d floor20,12%d owners%d\n",tick,s->world.gameTick,
  dm1central_square(s,20,14),dm1central_square(s,20,13),chain_has(s,2,20,14,weight),chain_has(s,2,20,12,weight),dm1cavern_owners(s,weight));
 GEM_REQUIRE((dm1central_square(s,20,14)&8)&&!chain_has(s,2,20,14,weight)&&chain_has(s,2,20,12,weight)&&
  dm1cavern_owners(s,weight)==1&&memcmp(tpPayload,tpRaw+2,4)==0&&memcmp(weightPayload,weightRaw+2,2)==0,
  "actual timed scope0 activation moves the very same physical weight to20,12 and preserves its sole raw/typed owner");
 while(s->world.gameTick<tick+5)idle(s,1);
 GEM_REQUIRE(!(dm1central_square(s,20,14)&8)&&(dm1central_square(s,20,13)&8)&&
  dm1cavern_walk(s,fb,20,12,2)&&M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM)!=M11_GAME_INPUT_IGNORED&&
  (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==weight&&dm1cavern_owners(s,weight)==1,
  "delayed CLEAR disables TP31, source removal opens the pit and ordinary UI retrieves the transported weight");
 tick=s->world.gameTick;
 GEM_REQUIRE(dm1heal_click(s,fb,100,75)&&s->world.gameTick==tick+1&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,
  "actual F0375 upper-viewport throw launches the same weight over the open pit and pays one source command tick");
 int projectile=-1;for(int i=0;i<PROJECTILE_LIST_CAPACITY;i++)if(s->world.projectiles.entries[i].reserved3&&
  (s->world.projectiles.entries[i].reserved1&0x3fff)==weight){GEM_REQUIRE(projectile<0,"one actual physical throw has only one projectile owner");projectile=i;}
 int throwEvents=dm1gem_projectile_events(s,projectile);
 GEM_REQUIRE(projectile>=0&&throwEvents==1&&dm1cavern_owners(s,weight)==0&&key_owner_count(s,(unsigned short)(0x3800|projectile))==1&&
  (s->world.things->projectiles[projectile].slot&0x3fff)==weight&&
  dm1topaz_word(s->world.things->rawThingData[THING_TYPE_PROJECTILE]+projectile*8+2)==s->world.things->projectiles[projectile].slot,
  "genuine F0328 projectile creation retains the original associated item before landing");
 int landingSounds=0;
 for(int wait=0;wait<64&&!chain_has(s,2,20,14,weight);wait++) {
  idle(s,1);
  for(int event=0;event<s->lastTickResult.emissionCount;event++) {
   const struct TickEmission_Compat *e=&s->lastTickResult.emissions[event];
   landingSounds+=e->kind==EMIT_SOUND_REQUEST&&e->payload[0]==DM1_SND_SWITCH&&e->payload[1]==20&&e->payload[2]==14&&e->payload[3]==2;
  }
 }
 GEM_REQUIRE(landingSounds==1,"source F0276 audible96 emits exactly one switch request at20,14/map2 when the actual thrown weight lands");
 GEM_REQUIRE(chain_has(s,2,20,14,weight)&&dm1cavern_owners(s,weight)==1&&memcmp(weightPayload,weightRaw+2,2)==0&&
  dm1topaz_word(weightRaw)==s->world.things->weapons[THING_GET_INDEX(weight)].next&&
  !s->world.projectiles.entries[projectile].reserved3,
  "real trajectory lands the same uniquely owned weapon on20,14 without a duplicate projectile association");
 idle(s,3);
 GEM_REQUIRE(!(dm1central_square(s,20,13)&8)&&(dm1central_square(s,22,12)&7)==0&&dm1iron_party_alive(s)&&
  memcmp(lock13,s->world.things->rawThingData[THING_TYPE_SENSOR]+13*8,8)==0&&memcmp(door31,s->world.things->rawThingData[THING_TYPE_DOOR]+31*4,4)==0&&
  dm1cavern_owners(s,katana)==1&&s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==katana,
  "actual returned weight closes the pit, remote Door46 opens and the third Gold lock remains an untouched closed control");
 fprintf(stderr,"actual Gem weight/TP/throw endpoint20,12S tick%u weight%04x owners%d\n",s->world.gameTick,weight,dm1cavern_owners(s,weight));
 GEM_REQUIRE(s->world.things->projectiles[projectile].next==THING_NONE&&
  dm1topaz_word(s->world.things->rawThingData[THING_TYPE_PROJECTILE]+projectile*8)==THING_NONE&&
  s->world.things->projectiles[projectile].eventIndex==
   dm1topaz_word(s->world.things->rawThingData[THING_TYPE_PROJECTILE]+projectile*8+6)&&
  key_owner_count(s,(unsigned short)(0x3800|projectile))==0,
  "actual landed throw retires its raw/typed native C14 and physical lifetime while retaining the source event index");
 GEM_REQUIRE(dm1gem_projectile_events(s,projectile)==0,
  "the actually retired thrown C14 has no future source movement-event owner");
 static const int winding[][3]={{21,12,1},{23,12,0},{23,10,3},{21,10,0},{21,8,1},{25,8,2},{25,13,1},
  {29,13,0},{29,9,3},{27,9,0},{27,7,1},{29,7,0},{29,5,3},{27,5,0},{27,2,3}};
 GEM_REQUIRE(dm1cavern_path(s,fb,winding,15)&&dm1iron_party_alive(s),
  "follow the genuine winding Gem corridor through actual live creature frontiers without crossing nearby party teleporters");
 GEM_REQUIRE(dm1gem_raw_sensor(s,483,0x4c66,0x0001,0xe890,0x0010)&&dm1gem_raw_sensor(s,102,0xfffe,0x0001,0xc0c0,0x0ed0)&&
  F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,2,26,2)==0x4de3&&
  dm1central_square(s,27,1)==0xc0,"exact original east-face local483 and SET102 own the closed hidden Gem fakewall");
 unsigned char hiddenExpected[2][8];memcpy(hiddenExpected[0],s->world.things->rawThingData[THING_TYPE_SENSOR]+483*8,8);
 memcpy(hiddenExpected[1],s->world.things->rawThingData[THING_TYPE_SENSOR]+102*8,8);
 hiddenExpected[0][0]=0xfe;hiddenExpected[0][1]=0xff;hiddenExpected[1][0]=0xe3;hiddenExpected[1][1]=0x4d;
 tick=s->world.gameTick;
 GEM_REQUIRE(dm1gem_wall_click(s,fb)&&dm1matrix_events(s,27,1,0,tick+1)==1&&
  F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,2,26,2)==0x4c66&&
  memcmp(hiddenExpected[0],s->world.things->rawThingData[THING_TYPE_SENSOR]+483*8,8)==0&&
  memcmp(hiddenExpected[1],s->world.things->rawThingData[THING_TYPE_SENSOR]+102*8,8)==0&&s->world.things->sensors[483].sensorType==1,
  "one genuine hidden button click rotates both retained C001 owners and queues exact delay1 fakewall SET");
 idle(s,2);
 GEM_REQUIRE(dm1central_square(s,27,1)==0xc4&&dm1cavern_walk(s,fb,27,1,3)&&chain_has(s,2,26,1,0x2820)&&
  F0512_DUNGEON_GetThingNext_Compat(s->world.things,0x2820)==0x68da&&
  dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+32*4)==0x68da&&
  s->world.things->junks[32].type==26&&dm1_v1_dungeon_get_object_type_pc34(s->world.things,0x2820)==129&&
  dm1cavern_owners(s,0x2820)==1&&dm1cavern_owners(s,0x28da)==1,
  "real opened fakewall exposes the original Blue Gem subtype26 canonical129 with its original food next owner");
 for(int attempt=0;attempt<2;attempt++) {
  M11_Dm1FloorItemHostPresentationReceipt r;M11_GameView_Draw(s,fb,320,200);M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
  GEM_REQUIRE(r.valid&&r.floorItemLane&&dm1heal_click(s,fb,r.destinationX+r.destinationW/2,r.destinationY+r.destinationH/2),
   "ordinary pointer picks only the actually rendered Gem-room pile object");
  unsigned short t=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
  GEM_REQUIRE(t!=THING_NONE&&((t&0x3fff)==0x2820||(t&0x3fff)==0x28da)&&
   !chain_has(s,2,26,1,t)&&dm1cavern_owners(s,t)==1&&dm1gem_store(s,fb),
   "genuine Gem and any exposed original food transfer through cursor to ordinary inventory with one owner");
  if((t&0x3fff)==0x2820)break;
 }
 GEM_REQUIRE(dm1cavern_owners(s,0x2820)==1&&!chain_has(s,2,26,1,0x2820)&&dm1cavern_owners(s,0x28da)==1,
  "original Blue Gem is genuinely carried and the original food owner remains preserved");
 fprintf(stderr,"actual Gem129 pickup27,1W tick%u HP%u/%u/%u\n",s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
 static const int reverse[][3]={{27,2,2},{27,5,1},{29,5,2},{29,7,3},{27,7,2},{27,9,1},{29,9,2},{29,13,3},
  {25,13,0},{25,8,3},{21,8,2},{21,10,1},{23,10,2},{23,12,3},{21,12,3},{20,12,2},{20,14,1},{21,14,2}};
 dm1cavern_northern_live_path=1;
 int reversePassed=dm1cavern_path(s,fb,reverse,18);
 dm1cavern_northern_live_path=0;
 GEM_REQUIRE(reversePassed&&chain_has(s,2,20,14,weight)&&dm1cavern_owners(s,weight)==1&&
  !(dm1central_square(s,20,13)&8)&&!(dm1central_square(s,20,14)&8),
  "reverse the authentic corridor and physically cross the pit held closed by the same returned weight");
 GEM_REQUIRE(dm1gem_raw_sensor(s,100,0xfffe,0x4084,0x91c0,0x75a0)&&chain_has(s,2,21,15,0x0c64)&&
  (dm1central_square(s,22,14)&7)==4&&!s->world.things->doors[45].button&&
  dm1topaz_word(s->world.things->rawThingData[THING_TYPE_DOOR]+45*4+2)==0x0023&&
  dm1gem_retrieve(s,fb,0x2820)&&dm1_v1_dungeon_get_object_type_pc34(s->world.things,0x2820)==129,
  "original reusable canonical129 C004 hundred and buttonless Door45 require the actually carried Blue Gem");
 unsigned char gemPayload[2],gemGate[8];unsigned char *gemRaw=s->world.things->rawThingData[THING_TYPE_JUNK]+32*4;
 memcpy(gemPayload,gemRaw+2,2);memcpy(gemGate,s->world.things->rawThingData[THING_TYPE_SENSOR]+100*8,8);
 tick=s->world.gameTick;
 GEM_REQUIRE(dm1matrix_events(s,22,14,0,tick+3)==0&&dm1gem_wall_click(s,fb)&&s->world.gameTick==tick+1&&
  DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&dm1matrix_events(s,22,14,0,tick+3)==1&&
  dm1cavern_owners(s,0x2820)==0&&s->world.things->junks[32].next==THING_NONE&&dm1topaz_word(gemRaw)==THING_NONE&&
  memcmp(gemPayload,gemRaw+2,2)==0&&memcmp(gemGate,s->world.things->rawThingData[THING_TYPE_SENSOR]+100*8,8)==0&&
  s->world.things->sensors[100].sensorType==4,
  "genuine Gem use retires exactly its raw/typed item owner, retains non-OnceOnly C004 and queues exact delay3 Door45 SET");
 idle(s,18);
 GEM_REQUIRE((dm1central_square(s,22,14)&7)==0,"actual delayed Gem event animates the genuine buttonless southern door open");
 static const int southern[][3]={{23,14,2},{23,17,3},{22,17,2},{22,19,1},{25,19,0},{25,18,0}};
 GEM_REQUIRE(dm1cavern_path(s,fb,southern,6)&&chain_has(s,2,25,17,0x2821)&&dm1cavern_owners(s,0x2821)==1&&
  s->world.things->junks[33].type==17&&dm1_v1_dungeon_get_object_type_pc34(s->world.things,0x2821)==184&&
  dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+33*4)==THING_ENDOFLIST&&
  dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+33*4+2)==0x0091,
  "the actually opened Gem gate gives natural access to original singleton Gold2821 canonical184");
 M11_Dm1FloorItemHostPresentationReceipt goldReceipt;M11_GameView_Draw(s,fb,320,200);M11_GameView_GetDm1FloorItemHostPresentationReceipt(&goldReceipt);
 GEM_REQUIRE(goldReceipt.valid&&goldReceipt.floorItemLane&&dm1heal_click(s,fb,goldReceipt.destinationX+goldReceipt.destinationW/2,goldReceipt.destinationY+goldReceipt.destinationH/2)&&
  (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==0x2821&&!chain_has(s,2,25,17,0x2821)&&
  dm1cavern_owners(s,0x2821)==1&&dm1gem_store(s,fb),
  "ordinary rendered pickup and real backpack UI obtain and preserve the original third Gold key");
 static const int returnDoor[][3]={{25,19,3},{22,19,0},{22,17,1},{23,17,0},{23,14,3},{19,14,3}};
 GEM_REQUIRE(dm1cavern_path(s,fb,returnDoor,6)&&dm1cavern_button(s,fb,18,14,25,0x60),
  "ordinary reverse travel reaches and reopens the genuinely closed original Gem entrance button");
 static const int thirdExit[][3]={{17,14,3},{14,17,2},{14,20,1},{15,20,2},{15,30,1},{25,30,0}};
 GEM_REQUIRE(dm1cavern_path(s,fb,thirdExit,6)&&dm1gem_retrieve(s,fb,0x2821)&&
  memcmp(lock13,s->world.things->rawThingData[THING_TYPE_SENSOR]+13*8,8)==0&&
  memcmp(door31,s->world.things->rawThingData[THING_TYPE_DOOR]+31*4,4)==0&&
  (dm1central_square(s,26,30)&7)==4,
  "carry the genuine third Gold to its untouched original lock13 and closed Door31");
 const struct DungeonSensor_Compat lock=s->world.things->sensors[13];
 GEM_REQUIRE(lock.sensorType==4&&lock.sensorData==184&&lock.onceOnly&&!lock.localEffect&&!lock.revertEffect&&
  lock.effect==0&&lock.value==1&&lock.targetMapX==26&&lock.targetMapY==30&&chain_has(s,2,25,29,0x8c0d),
  "exact original OnceOnly C004 thirteen removes canonical184 for delay1 SET of the third exit door");
 unsigned char keyPayload[2],expectedLock[8];unsigned char *keyRaw=s->world.things->rawThingData[THING_TYPE_JUNK]+33*4;
 memcpy(keyPayload,keyRaw+2,2);memcpy(expectedLock,lock13,8);expectedLock[2]&=0x80;
 tick=s->world.gameTick;
 GEM_REQUIRE(dm1gem_wall_click(s,fb)&&s->world.gameTick==tick+1&&dm1matrix_events(s,26,30,0,tick+1)==1&&
  DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&dm1cavern_owners(s,0x2821)==0&&
  dm1topaz_word(keyRaw)==THING_NONE&&s->world.things->junks[33].next==THING_NONE&&memcmp(keyPayload,keyRaw+2,2)==0&&
  memcmp(expectedLock,s->world.things->rawThingData[THING_TYPE_SENSOR]+13*8,8)==0&&s->world.things->sensors[13].sensorType==0,
  "actual third Gold use retires only its exact item lifetime and disables OnceOnly13 while queuing original delay1 SET");
 idle(s,16);
 GEM_REQUIRE((dm1central_square(s,26,30)&7)==0&&dm1cavern_face(s,1)&&input(s,M12_MENU_INPUT_UP)&&pose(s,2,26,30,1)&&dm1iron_party_alive(s),
  "actual delayed third door animation admits the original living party through the final Gold exit");
 GEM_REQUIRE(chain_has(s,2,20,14,weight)&&dm1cavern_owners(s,weight)==1&&memcmp(weightPayload,weightRaw+2,2)==0&&
  memcmp(tpPayload,tpRaw+2,4)==0&&memcmp(padPayload,padRaw+2,6)==0&&!(dm1central_square(s,20,13)&8)&&
  !(dm1central_square(s,20,14)&8)&&dm1cavern_owners(s,katana)==1&&
  s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==katana&&
  dm1cavern_watch_c14(s,"third Gold endpoint"),
  "same authentic weight holds the pit closed after the source TP cycle while original Katana and native projectile lifetimes survive");
 for(int item=0;item<carriedCount;item++) {
  unsigned short t=carriedAtStart[item];int eaten=THING_GET_TYPE(t)==THING_TYPE_JUNK&&dm1cavern_consumed_food[THING_GET_INDEX(t)];
  GEM_REQUIRE((eaten?dm1gem_retired_lifetime(s,t):dm1cavern_owners(s,t)==1),
   "every real initial inventory gear owner survives or has its exact source-proven food eating retirement");
 }
 for(unsigned item=0;item<sizeof(retained)/sizeof(retained[0]);item++) {
  unsigned short t=retained[item];int eaten=THING_GET_TYPE(t)==THING_TYPE_JUNK&&dm1cavern_consumed_food[THING_GET_INDEX(t)];
  GEM_REQUIRE((eaten?dm1gem_retired_lifetime(s,t):dm1cavern_owners(s,t)==1),
   "all preceding original owners remain unique except precisely source-proven eaten food lifetimes");
 }
 static const unsigned short contents[]={0x28d2,0x28d1,0x1c05,0x1c04,0x2819,0x2818};
 unsigned short remaining[6];int remainingCount=0;
 for(int i=0;i<6;i++)if(!(THING_GET_TYPE(contents[i])==THING_TYPE_JUNK&&dm1cavern_consumed_food[THING_GET_INDEX(contents[i])]))remaining[remainingCount++]=contents[i];
 unsigned short remainingHead=remainingCount?remaining[0]:THING_ENDOFLIST;
 GEM_REQUIRE(s->world.things->containers[1].slot==remainingHead&&dm1topaz_word(s->world.things->rawThingData[THING_TYPE_CONTAINER]+10)==remainingHead,
  "original central chest keeps the exact raw/typed surviving-content head after genuine food consumption");
 for(int i=0;i<remainingCount;i++) {
  unsigned short t=remaining[i],next=i+1<remainingCount?remaining[i+1]:THING_ENDOFLIST;
  GEM_REQUIRE(F0512_DUNGEON_GetThingNext_Compat(s->world.things,t)==next&&dm1topaz_word(s->world.things->rawThingData[THING_GET_TYPE(t)]+THING_GET_INDEX(t)*4)==next,
   "remaining original food, scroll and coin owners keep their exact raw/typed central chest chain order");
 }
 for(int i=0;i<2;i++) {
  if(!dm1gem_retired_lifetime(s,previousGold[i])&&
     !dm1gem_screamer_ration_successor(s,previousGold[i])) {
   int index=THING_GET_INDEX(previousGold[i]);
   fprintf(stderr,"Gem preceding Gold %04x owners%d rawNext%04x rawPayload%04x typedNext%04x type%d tracked%d\n",
    previousGold[i],dm1cavern_owners(s,previousGold[i]),
    dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+index*4),
    dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+index*4+2),
    s->world.things->junks[index].next,s->world.things->junks[index].type,dm1gem_reused_junk[index]);
  }
  GEM_REQUIRE(dm1gem_retired_lifetime(s,previousGold[i])||dm1gem_screamer_ration_successor(s,previousGold[i]),
   "each preceding Gold lifetime is retired or has one exact source-proven successor item owner");
 }
 for(int i=0;i<2;i++)GEM_REQUIRE(memcmp(previousLocks[i],s->world.things->rawThingData[THING_TYPE_SENSOR]+(11+i)*8,8)==0&&
  memcmp(previousDoors[i],s->world.things->rawThingData[THING_TYPE_DOOR]+(29+i)*4,4)==0&&(dm1central_square(s,22+i*2,30)&7)==0,
  "both genuinely consumed preceding Gold locks and open exit doors remain unchanged controls");
 GEM_REQUIRE(s->world.things->potions[21].type==20||
  (s->world.things->potions[21].type==14&&dm1cavern_prepared_flask==0x2015&&
   memcmp(dm1cavern_prepared_payload,s->world.things->rawThingData[THING_TYPE_POTION]+21*4+2,2)==0),
  "the unique original flask is source-empty after actual drinking or retains the exact genuinely brewed unused dose");
 for(int item=0;item<dm1gem_supply_count;item++) {
  unsigned short t=dm1gem_supply_items[item];int type=THING_GET_TYPE(t),index=THING_GET_INDEX(t);
  int eaten=type==THING_TYPE_JUNK&&dm1cavern_consumed_food[index];
  GEM_REQUIRE((eaten?dm1gem_retired_lifetime(s,t):dm1cavern_owners(s,t)==1)&&
   (eaten&&dm1gem_reused_junk[index]||memcmp(dm1gem_supply_payload[item],s->world.things->rawThingData[type]+index*4+2,2)==0),
   "every genuine Matrix supply and mixed-pile equipment retains exact payload with one owner or proven food retirement");
 }
 fprintf(stderr,"actual Room Of The Gem third Gold endpoint map2=26,30,E tick%u HP%u/%u/%u weight%04x owners%d\n",s->world.gameTick,
  s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,weight,dm1cavern_owners(s,weight));
 return 1;
}
#undef GEM_REQUIRE
#endif
