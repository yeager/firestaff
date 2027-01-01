/* Actual F0070 formation and bounded ordinary movement lure. All six
 * loop squares are original map3 corridors; never project an NPC move.
 * Include after the Teowand poison/death/retreat helpers. */
#ifndef DM1_PC34_MAP3_FRONTIER_TACTICS_REAL_H
#define DM1_PC34_MAP3_FRONTIER_TACTICS_REAL_H
static int dm1wt_formation_with_protected_fighter(M11_GameViewState *s,unsigned char *fb,int protectFighter)
{
 /* Put the champion with the greatest current-health fraction in the
  * front cell. Keep IAIDO as the attacker only when she is not the least
  * resilient member; all changes still go through the ordinary F0070 drag. */
 int front=0;
 for(int h=1;h<3;h++) {
  uint64_t candidate=(uint64_t)s->world.party.champions[h].hp.current*s->world.party.champions[front].hp.maximum;
  uint64_t current=(uint64_t)s->world.party.champions[front].hp.current*s->world.party.champions[h].hp.maximum;
  /* The normal Arena probe breaks equal fractions by actual remaining HP;
   * the selected champion still moves through the same F0070 pointer path. */
  if(candidate>current || (candidate==current && s->world.party.mapIndex==7 &&
      getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES") &&
      s->world.party.champions[h].hp.current>s->world.party.champions[front].hp.current))front=h;
 }
 /* The map3 Rockpile receipt is deliberately a real Katana action by IAIDO.
  * Keep its owner in a source-valid front cell even when another champion
  * has a healthier HP fraction; otherwise the menu exposes no melee contact. */
 if(!protectFighter&&s->world.party.mapIndex==3&&s->world.party.champions[1].hp.current&&
    (s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]&0x3fffu)==0x1406u)
  front=1;
 int back=(front+1)%3;if(back==1&&front!=2)back=2;
 /* The no-refill route reserves the rear caster position for CHANI.
  * Both other living heroes occupy the two front cells; selecting just
  * one tank previously left CHANI exposed in the other front cell. */
 if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES") && s->world.party.mapIndex>=7) {
  WT_REQUIRE(s->world.party.championCount==3&&s->world.party.champions[0].hp.current&&
   s->world.party.champions[1].hp.current&&s->world.party.champions[2].hp.current,
   "normal formation requires the actual three living recruited champions");
  /* On the last levels WUUF brews the healing draughts behind HALK. */
  back=s->world.party.mapIndex>=9&&
   s->world.party.champions[0].hp.current>s->world.party.champions[2].hp.current?2:0;
  front=s->world.party.champions[1].hp.current>=s->world.party.champions[2-back].hp.current?1:2-back;
 }
 if(protectFighter) {
  WT_REQUIRE(s->world.party.mapIndex==3&&s->world.party.champions[1].hp.current,
   "a living map3 fighter may move behind the two surviving door guards");
  front=0;back=1;
 }
 int middle=3-front-back;
 static const int heroes[3]={0,1,2};
 int targets[3]={0,0,0};targets[front]=1;targets[back]=3;targets[3-front-back]=0;
 /* Derive source positions from champion identity; move the front out first,
  * then fill middle/back through normal clicks to avoid accidental swaps. */
 int moveOrder[3]={front,back,3-front-back};
 for(int step=0;step<3;step++) {
  int hero=moveOrder[step],target=targets[hero],source=(s->world.party.champions[hero].cell+4-s->world.party.direction)&3;
  if(source==target)continue;
  CsbV1F0070ChampionFormationStatePc34 projected;CsbV1F0070ChampionFormationReceiptPc34 receipt;
  memset(&projected,0,sizeof(projected));projected.champion_count=s->world.party.championCount;projected.party_direction=s->world.party.direction;
  for(int i=0;i<3;i++){projected.cell[i]=s->world.party.champions[i].cell;projected.direction[i]=s->world.party.champions[i].direction;}
  WT_REQUIRE(csb_v1_f0070_champion_formation_click_pc34(&projected,source,&receipt)&&receipt.picked_up&&
   csb_v1_f0070_champion_formation_click_pc34(&projected,target,&receipt)&&receipt.released,
   "independent source F0070 predicts the actual chosen move or occupied-cell swap");
  int sx,sy,sw,sh,tx,ty,tw,th;
  WT_REQUIRE(M11_GameView_GetV1ChampionIconZone(source,&sx,&sy,&sw,&sh)&&M11_GameView_GetV1ChampionIconZone(target,&tx,&ty,&tw,&th),
   "genuine source champion icons expose their visible pointer rectangles");
  /* Leave the prior C33 mouse region through an actual pointer transition
   * before pressing the champion icon, as the already verified west-food
   * F0070 path does. */
  (void)M11_GameView_HandlePointerMove(s,sx+sw/2,sy+sh/2);
  if(M11_GameView_UsesDm1SourceCommandQueue(s))
   for(int guard=0;guard<64&&s->dm1V1MovementPipeline.commandQueue.count;guard++)
    (void)M11_GameView_PollDm1SourceCommands(s);
  M11_GameView_Draw(s,fb,320,200);uint32_t tick=s->world.gameTick,rng=s->world.masterRng.seed;
  unsigned short held=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
  int press=held==THING_NONE?M11_GameView_HandlePointerButton(s,sx+sw/2,sy+sh/2,M11_DM1_MOUSE_MASK_LEFT):M11_GAME_INPUT_IGNORED;
  int picked=s->dm1HeldChampionIconOrdinal==(unsigned)source+1;
  int move=picked?M11_GameView_HandlePointerMove(s,tx+tw/2,ty+th/2):M11_GAME_INPUT_IGNORED;
  int release=move!=M11_GAME_INPUT_IGNORED?M11_GameView_HandlePointerButtonRelease(s,tx+tw/2,ty+th/2,M11_DM1_MOUSE_MASK_LEFT):M11_GAME_INPUT_IGNORED;
  int retained=s->dm1HeldChampionIconOrdinal==0&&s->world.gameTick==tick&&s->world.masterRng.seed==rng&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==held;
  if(press==M11_GAME_INPUT_IGNORED||!picked||move==M11_GAME_INPUT_IGNORED||release==M11_GAME_INPUT_IGNORED||!retained)
   fprintf(stderr,"F0070 drag fail hero%d cell%d->%d press%d picked%d heldOrdinal%u move%d release%d retained%d tick%u/%u rng%08x/%08x cursor%04x/%04x zone%d,%d-%d,%d to%d,%d-%d,%d\n",hero,source,target,press,picked,s->dm1HeldChampionIconOrdinal,move,release,retained,tick,s->world.gameTick,rng,s->world.masterRng.seed,held,DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s),sx,sy,sw,sh,tx,ty,tw,th);
  WT_REQUIRE(press!=M11_GAME_INPUT_IGNORED&&picked&&move!=M11_GAME_INPUT_IGNORED&&release!=M11_GAME_INPUT_IGNORED&&retained,
   "real formation drag preserves GT/RNG and the empty object cursor before any subsequent redraw");
  for(int i=0;i<3;i++)WT_REQUIRE(s->world.party.champions[i].cell==projected.cell[i]&&s->world.party.champions[i].direction==projected.direction[i],
   "actual tactical cells and individual directions exactly match independent source F0070 without direct state writes");
  (void)M11_GameView_HandlePointerMove(s,225,32);
 }
 (void)middle;
 WT_REQUIRE(((s->world.party.champions[front].cell+4-s->world.party.direction)&3)==1&&
  ((s->world.party.champions[back].cell+4-s->world.party.direction)&3)==3,
  "genuine pointer input places the selected front and rear champions in their intended cells");
 WT_REQUIRE(s->world.things->junkCount>=3&&s->world.things->junkCount<=1024,"source fixed-possession census stays inside the actual bounded JUNK pool");
 memset(dm1gem_unused_junk,0,sizeof(dm1gem_unused_junk));
 for(int i=0;i<s->world.things->junkCount-3;i++) {
  const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_JUNK]+i*4;
  dm1gem_unused_junk[i]=dm1topaz_word(raw)==THING_NONE&&s->world.things->junks[i].next==THING_NONE;
  memcpy(dm1gem_unused_payload[i],raw+2,2);
 }
 return 1;
}
static int dm1wt_front_formation(M11_GameViewState *s,unsigned char *fb)
{
 return dm1wt_formation_with_protected_fighter(s,fb,0);
}
static int dm1wt_hp_ready(const M11_GameViewState *s){for(int h=0;h<3;h++)if(s->world.party.champions[h].hp.current<s->world.party.champions[h].hp.maximum)return 0;return 1;}
/* A living bypass keeps both original Worm lifetimes intact. These are
 * observations of current raw/typed owners, never supplied combat outcomes. */
static int dm1wt_lure_owners(M11_GameViewState *s,const unsigned short hp[2][4],const unsigned char count[2])
{
 for(int n=0;n<2;n++) {
  int original=30+n;
  WT_REQUIRE(dm1m3_live(s,original)&&s->world.things->groups[original].count==count[n]&&
   memcmp(s->world.things->groups[original].health,hp[n],sizeof(hp[n]))==0,
   "actual living lure preserves both original Worm owners, raw/typed health and creature counts");
 }
 return 1;
}
enum dm1wt_lure_outcome {
 DM1WT_LURE_FAILED=0,
 DM1WT_LURE_PATH_OPEN=1,
 DM1WT_LURE_ADJACENT_WASP=2
};
/* Internal outcomes never cross the strict boolean wrapper below. */
static int dm1wt_lure_decision(M11_GameViewState *s,unsigned char *fb,int gi,int goalX,int goalY,int goalDirection,int *remaining)
{
 static const int loops[2][4][2]={{{11,29},{12,29},{12,30},{11,30}},
                                {{15,27},{16,27},{16,28},{15,28}}};
 unsigned short originalHp[2][4];unsigned char originalCount[2];
 for(int n=0;n<2;n++) {
  WT_REQUIRE(dm1m3_live(s,30+n),"both original Worms own their actual source lifetimes before the lure");
  memcpy(originalHp[n],s->world.things->groups[30+n].health,sizeof(originalHp[n]));
  originalCount[n]=s->world.things->groups[30+n].count;
 }
 int sense=1,stalled=0;
 while(*remaining>0) {
  int decision=256-(*remaining)--;
  if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES") && s->world.things->potions[21].type==10) {
   for(int h=0;h<3;h++)if(s->world.lifecycle.champions[h].poisonEventCount) {
    WT_REQUIRE(dm1prisoner_drink_antivenin(s,fb,h),"actual antivenin cancels native poison during the living lure");
    break;
   }
  }
  WT_REQUIRE(dm1fd_apply_early_combat_assist_for_test(s,"worm-lure-decision"),
   "enabled early-combat assist requires all three original heroes alive before a real lure decision");
  WT_REQUIRE(dm1cavern_wait_step_gate(s)&&dm1wt_poison(s)&&dm1m3_live(s,gi)&&
   dm1wt_lure_owners(s,originalHp,originalCount),"finite ordinary lure waits actual gates and preserves its living source owners");
  if(dm1m3_walk_one(s,goalX,goalY,goalDirection,0)){
   fprintf(stderr,"actual Worm%d living loop bypass sourcepath opens goal%d,%d,d%d party%d,%d,d%d GT%u decisions%d\n",gi,goalX,goalY,goalDirection,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,decision);return DM1WT_LURE_PATH_OPEN;
  }
  /* ReDMCSB DEFS.H:1356/1602: type17 is a material Giant Wasp;
   * Ghost is type8 (:1347). Choose from actual native owners/attributes. */
  if(s->world.things->groups[25].health[0]) {
   int wx=-1,wy=-1;unsigned wc=0;
   if(locate_group(s,25,&wx,&wy,&wc)==3&&
      abs(wx-s->world.party.mapX)+abs(wy-s->world.party.mapY)==1) {
    struct DungeonGroup_Compat *wasp=&s->world.things->groups[25];
    struct DM1CreatureInfo_Compat info;
    WT_REQUIRE(wasp->creatureType==17&&wasp->count==0&&wasp->slot==THING_ENDOFLIST&&
     dm1m3_live(s,25)&&dm1cavern_owners(s,0x1019)==1&&dm1m3_group(s,wx,wy)==25&&
     F0890d_ORCH_GetCreatureInfoForWorld_Compat(&s->world,17,&info)&&
     !(info.attributes&CREATURE_ATTR_MASK_NON_MATERIAL)&&dm1wt_lure_owners(s,originalHp,originalCount),
     "only the actually adjacent unique material original Wasp owner yields the living-Worm planner to real combat");
    fprintf(stderr,"WORM_LURE frontier Wasp25 type%d attr%04x actual%d,%d party%d,%d GT%u decisions%d remaining%d WormOwnersIntact1\n",
     wasp->creatureType,(unsigned)info.attributes,wx,wy,s->world.party.mapX,s->world.party.mapY,s->world.gameTick,decision,*remaining);
    return DM1WT_LURE_ADJACENT_WASP;
   }
  }
  int gx,gy;unsigned cells;
  WT_REQUIRE(locate_group(s,gi,&gx,&gy,&cells)==3,"lure reads the selected Worm's actual physical map3 owner");
  if(abs(gx-s->world.party.mapX)+abs(gy-s->world.party.mapY)==1) {
   int face=gx>s->world.party.mapX?1:gx<s->world.party.mapX?3:gy>s->world.party.mapY?2:0;
   if(s->world.party.direction!=face){
    WT_REQUIRE(dm1cavern_face(s,face)&&dm1wt_front_formation(s,fb)&&dm1wt_poison(s)&&
     dm1wt_lure_owners(s,originalHp,originalCount),"ordinary turns and source F0070 protect the actual front while both Worm owners remain intact");continue;
   }
  }
  int currentLoop=-1,at=-1,reachable[2][4];
  for(int ring=0;ring<2;ring++)for(int k=0;k<4;k++) {
   int vx=loops[ring][k][0],vy=loops[ring][k][1];
   WT_REQUIRE((dm1m3_square(s,vx,vy)>>5)==DUNGEON_ELEMENT_CORRIDOR,
    "every proposed ring vertex is an actual source corridor, never a transport shortcut");
   reachable[ring][k]=dm1m3_group(s,vx,vy)<0&&
    dm1m3_walk_one(s,vx,vy,s->world.party.direction,0);
   if(s->world.party.mapX==vx&&s->world.party.mapY==vy){currentLoop=ring;at=k;}
  }
  int tx=-1,ty=-1;
  if(at>=0) {
   int next=(at+sense+4)%4;
   if(!reachable[currentLoop][next]){sense=-sense;next=(at+sense+4)%4;}
   if(reachable[currentLoop][next]){tx=loops[currentLoop][next][0];ty=loops[currentLoop][next][1];}
  }
  /* Every vertex is a possible entry. Two blocked historical anchors do
   * not establish that either entire loop is unreachable. */
  if(tx<0) {
   int best=999;
   for(int ring=0;ring<2;ring++)for(int k=0;k<4;k++)if(reachable[ring][k]) {
    int vx=loops[ring][k][0],vy=loops[ring][k][1];
    int distance=abs(vx-s->world.party.mapX)+abs(vy-s->world.party.mapY);
    if(distance>0&&distance<best){best=distance;tx=vx;ty=vy;}
   }
  }
  if(tx<0) {
   fprintf(stderr,"WORM_LURE frontier selected%d at%d,%d party%d,%d,d%d goal%d,%d,d%d stalled%d GT%u\n",
    gi,gx,gy,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,goalX,goalY,goalDirection,stalled,s->world.gameTick);
   for(int ring=0;ring<2;ring++)for(int k=0;k<4;k++)
    fprintf(stderr,"WORM_LURE ring%d vertex%d,%d sourcePath%d occupant%d\n",ring,loops[ring][k][0],loops[ring][k][1],reachable[ring][k],dm1m3_group(s,loops[ring][k][0],loops[ring][k][1]));
   for(int group=0;group<s->world.things->groupCount;group++)if(s->world.things->groups[group].health[0]){
    int ox,oy;
    if(locate_group(s,group,&ox,&oy,NULL)==3&&abs(ox-s->world.party.mapX)+abs(oy-s->world.party.mapY)<=8)
     fprintf(stderr,"WORM_LURE actual group%d type%d at%d,%d count%d HP%u/%u/%u/%u\n",group,s->world.things->groups[group].creatureType,ox,oy,s->world.things->groups[group].count+1,s->world.things->groups[group].health[0],s->world.things->groups[group].health[1],s->world.things->groups[group].health[2],s->world.things->groups[group].health[3]);
   }
   WT_REQUIRE(++stalled<=40,"bounded real retreat/AI observations retain an unresolved all-vertex frontier as failure");
   int px=s->world.party.mapX,py=s->world.party.mapY;uint32_t t=s->world.gameTick;
   WT_REQUIRE(dm1wt_retreat(s)&&dm1wt_poison(s)&&dm1wt_lure_owners(s,originalHp,originalCount),
    "actual distance-increasing retreat uses only genuinely passable unoccupied floors");
   if(s->world.gameTick==t)WT_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&
    dm1wt_poison(s)&&dm1wt_lure_owners(s,originalHp,originalCount),"when no safer edge exists one real AI phase precedes fresh path queries");
   fprintf(stderr,"WORM_LURE actual retreat%d,%d->%d,%d GT%u->%u\n",px,py,s->world.party.mapX,s->world.party.mapY,t,s->world.gameTick);
   continue;
  }
  stalled=0;
  int px=s->world.party.mapX,py=s->world.party.mapY,pd=s->world.party.direction;uint32_t t=s->world.gameTick;
  WT_REQUIRE(dm1m3_walk_one(s,tx,ty,pd,1)&&dm1wt_poison(s)&&
   dm1wt_lure_owners(s,originalHp,originalCount)&&s->world.gameTick>t&&
   (s->world.party.mapX!=px||s->world.party.mapY!=py||s->world.party.direction!=pd),
   "one actual public input changes the reached pose before replanning; ignored passage is never accepted");
  fprintf(stderr,"actual living Worm lure%d decision%d edge%d,%d->%d,%d goal%d,%d T%u->%u actualWorm%d,%d\n",gi,decision,px,py,s->world.party.mapX,s->world.party.mapY,tx,ty,t,s->world.gameTick,gx,gy);
 }
 WT_REQUIRE(0,"bounded real loop lure must expose the genuine onward path with all original NPC owners alive");
}
/* Both route callers require a strict boolean. A frontier outcome is never
 * accepted as a reopened path; it runs the existing paid input controller. */
static int dm1wt_lure_loop(M11_GameViewState *s,unsigned char *fb,int gi,int goalX,int goalY,int goalDirection)
{
 unsigned short originalHp[2][4];unsigned char originalCount[2];
 for(int n=0;n<2;n++) {
  WT_REQUIRE(dm1m3_live(s,30+n),"both actual Worm owners exist before any living lure/combat handoff");
  memcpy(originalHp[n],s->world.things->groups[30+n].health,sizeof(originalHp[n]));
  originalCount[n]=s->world.things->groups[30+n].count;
 }
 int remaining=256;
 for(int phase=0;phase<2;phase++) {
  int outcome=dm1wt_lure_decision(s,fb,gi,goalX,goalY,goalDirection,&remaining);
  WT_REQUIRE(dm1wt_lure_owners(s,originalHp,originalCount),
   "both original Worm lifetimes remain unchanged across every lure decision phase");
  if(outcome==DM1WT_LURE_PATH_OPEN)return 1;
  if(outcome==DM1WT_LURE_FAILED)return 0;
  WT_REQUIRE(outcome==DM1WT_LURE_ADJACENT_WASP&&phase==0,
   "a distinct actual adjacent Wasp frontier permits one explicit combat handoff, never truthy path success");
  WT_REQUIRE(dm1g3_wasp_with_formation(s,fb,goalX,goalY,goalDirection,dm1wt_front_formation)&&
   dm1wt_poison(s)&&dm1wt_lure_owners(s,originalHp,originalCount),
   "separate genuine Wasp spell/melee or living bypass retains both original Worm lifetimes without health repair");
  fprintf(stderr,"WORM_LURE real Wasp frontier phase complete GT%u WormOwnersIntact1 remaining%d actualPath%d\n",
   s->world.gameTick,remaining,dm1m3_walk_one(s,goalX,goalY,goalDirection,0));
  if(dm1m3_walk_one(s,goalX,goalY,goalDirection,0))return 1;
 }
 WT_REQUIRE(0,"bounded actual Wasp combat and shared lure decision budget must expose the onward source path");
}
#endif
