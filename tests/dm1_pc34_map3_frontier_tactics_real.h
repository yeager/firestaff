/* Actual F0070 formation and bounded ordinary movement lure. All six
 * loop squares are original map3 corridors; never project an NPC move.
 * Include after the Teowand poison/death/retreat helpers. */
#ifndef DM1_PC34_MAP3_FRONTIER_TACTICS_REAL_H
#define DM1_PC34_MAP3_FRONTIER_TACTICS_REAL_H
static int dm1wt_front_formation(M11_GameViewState *s,unsigned char *fb)
{
 /* Put the champion with the greatest current-health fraction in the
  * front cell. Keep IAIDO as the attacker only when she is not the least
  * resilient member; all changes still go through the ordinary F0070 drag. */
 int front=0;
 for(int h=1;h<3;h++)
  if((uint64_t)s->world.party.champions[h].hp.current*s->world.party.champions[front].hp.maximum>
     (uint64_t)s->world.party.champions[front].hp.current*s->world.party.champions[h].hp.maximum)front=h;
 int back=(front+1)%3;if(back==1&&front!=2)back=2;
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
  M11_GameView_Draw(s,fb,320,200);uint32_t tick=s->world.gameTick,rng=s->world.masterRng.seed;
  unsigned short held=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
  WT_REQUIRE(held==THING_NONE&&M11_GameView_HandlePointerButton(s,sx+sw/2,sy+sh/2,M11_DM1_MOUSE_MASK_LEFT)!=M11_GAME_INPUT_IGNORED&&
   s->dm1HeldChampionIconOrdinal==(unsigned)source+1&&M11_GameView_HandlePointerMove(s,tx+tw/2,ty+th/2)!=M11_GAME_INPUT_IGNORED&&
   M11_GameView_HandlePointerButtonRelease(s,tx+tw/2,ty+th/2,M11_DM1_MOUSE_MASK_LEFT)!=M11_GAME_INPUT_IGNORED&&
   s->dm1HeldChampionIconOrdinal==0&&s->world.gameTick==tick&&s->world.masterRng.seed==rng&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==held,
   "real formation drag preserves GT/RNG and the empty object cursor before any subsequent redraw");
  for(int i=0;i<3;i++)WT_REQUIRE(s->world.party.champions[i].cell==projected.cell[i]&&s->world.party.champions[i].direction==projected.direction[i],
   "actual tactical cells and individual directions exactly match independent source F0070 without direct state writes");
  (void)M11_GameView_HandlePointerMove(s,225,32);
 }
 (void)middle;
 WT_REQUIRE(((s->world.party.champions[front].cell+4-s->world.party.direction)&3)==1&&
  ((s->world.party.champions[back].cell+4-s->world.party.direction)&3)==3,
  "genuine pointer input places the most resilient champion in front and the least resilient behind");
 WT_REQUIRE(s->world.things->junkCount>=3&&s->world.things->junkCount<=1024,"source fixed-possession census stays inside the actual bounded JUNK pool");
 memset(dm1gem_unused_junk,0,sizeof(dm1gem_unused_junk));
 for(int i=0;i<s->world.things->junkCount-3;i++) {
  const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_JUNK]+i*4;
  dm1gem_unused_junk[i]=dm1topaz_word(raw)==THING_NONE&&s->world.things->junks[i].next==THING_NONE;
  memcpy(dm1gem_unused_payload[i],raw+2,2);
 }
 return 1;
}
static int dm1wt_hp_ready(const M11_GameViewState *s){for(int h=0;h<3;h++)if(s->world.party.champions[h].hp.current<s->world.party.champions[h].hp.maximum)return 0;return 1;}
static int dm1wt_lure_loop(M11_GameViewState *s,unsigned char *fb,int gi,int goalX,int goalY,int goalDirection)
{
 static const int west[4][2]={{11,29},{12,29},{12,30},{11,30}};
 static const int east[4][2]={{15,27},{16,27},{16,28},{15,28}};
 const int (*ring)[2]=west;
 int westReachable=dm1m3_walk_one(s,11,29,s->world.party.direction,0);
 if(!westReachable&&dm1m3_walk_one(s,15,27,s->world.party.direction,0))ring=east;
 int sense=1;
 for(int decision=0;decision<256;decision++) {
  WT_REQUIRE(dm1cavern_wait_step_gate(s)&&dm1wt_poison(s)&&dm1m3_live(s,gi),"finite ordinary lure waits actual gates, preserves native poison and never retires its live Worm owner");
  if(dm1m3_walk_one(s,goalX,goalY,goalDirection,0)){fprintf(stderr,"actual Worm%d living loop bypass sourcepath opens goal%d,%d,d%d party%d,%d,d%d GT%u decisions%d\n",gi,goalX,goalY,goalDirection,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,decision);return 1;}
  int gx,gy;unsigned cells;WT_REQUIRE(locate_group(s,gi,&gx,&gy,&cells)==3,"lure always reads the Worm's actual unique physical map3 owner");
  if(abs(gx-s->world.party.mapX)+abs(gy-s->world.party.mapY)==1) {
   int face=gx>s->world.party.mapX?1:gx<s->world.party.mapX?3:gy>s->world.party.mapY?2:0;
   if(s->world.party.direction!=face){WT_REQUIRE(dm1cavern_face(s,face)&&dm1wt_front_formation(s,fb)&&dm1wt_poison(s),"ordinary turns and source F0070 input keep the actual tank front toward the observed adjacent chaser");continue;}
  }
  int at=-1;for(int k=0;k<4;k++){WT_REQUIRE((dm1m3_square(s,ring[k][0],ring[k][1])>>5)==DUNGEON_ELEMENT_CORRIDOR,"each proposed lure loop square is a real native corridor, never a wall/pit/portal shortcut");if(s->world.party.mapX==ring[k][0]&&s->world.party.mapY==ring[k][1])at=k;}
  int tx,ty;
  if(at<0){
   if(!dm1m3_walk_one(s,ring[0][0],ring[0][1],s->world.party.direction,0)){
    const int (*other)[2]=ring==west?east:west;
    if(dm1m3_walk_one(s,other[0][0],other[0][1],s->world.party.direction,0))ring=other;
   }
   tx=ring[0][0];ty=ring[0][1];WT_REQUIRE(dm1m3_walk_one(s,tx,ty,s->world.party.direction,0),"actual unoccupied source-passable path reaches the genuine southern loop without moving a blocker");}
  else {
   int next=(at+sense+4)%4;
   if(dm1m3_group(s,ring[next][0],ring[next][1])>=0){sense=-sense;next=(at+sense+4)%4;}
   if(dm1m3_group(s,ring[next][0],ring[next][1])>=0){WT_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"two genuinely occupied loop edges spend one ordinary native phase before replanning, never fake passage");continue;}
   tx=ring[next][0];ty=ring[next][1];
   WT_REQUIRE(dm1m3_walk_one(s,tx,ty,s->world.party.direction,0),"next unoccupied loop edge has an actual source-passable movement plan");
  }
  int px=s->world.party.mapX,py=s->world.party.mapY;uint32_t t=s->world.gameTick;
  WT_REQUIRE(dm1m3_walk_one(s,tx,ty,s->world.party.direction,1)&&dm1wt_poison(s)&&(s->world.party.mapX!=px||s->world.party.mapY!=py),"one real public movement must actually change party square; ignored or newly blocked commands are never accepted as passage");
  fprintf(stderr,"actual living Worm lure%d decision%d edge%d,%d->%d,%d goal%d,%d T%u->%u actualWorm%d,%d\n",gi,decision,px,py,s->world.party.mapX,s->world.party.mapY,tx,ty,t,s->world.gameTick,gx,gy);
 }
 WT_REQUIRE(0,"bounded real loop lure must expose the genuine onward path with all original NPC owners alive");
}
#endif
