/* Actual sight contact and bounded two-square live leash. No creature
 * pose, target, HP, RNG or timer is installed by this navigation helper.
 * The six loop cells and northern corridors are original map3 floors. */
#ifndef DM1_PC34_MAP3_PRISONER_LURE_REAL_H
#define DM1_PC34_MAP3_PRISONER_LURE_REAL_H
static int dm1prisoner_lured_group=-1;
static int dm1prisoner_contact(M11_GameViewState *s,unsigned char *fb)
{
 if(!pose(s,3,0,3,2))return 0;
 if(dm1m3_group(s,0,4)<0&&!dm1p_walk(s,fb,0,4,2))return 0;
 /* The destroyed-door square has a wall to its east. Take the next real
  * empty floor before waiting for contact; do not install a target or scent. */
 if(dm1m3_group(s,0,5)<0&&(!dm1cavern_wait_step_gate(s)||
    !dm1p_walk(s,fb,0,5,2)||!dm1wt_poison(s)))return 0;
 /* A second currently empty corridor floor permits a genuine adjacent
  * sight contact. Keep the original ATTACK/APPROACH predicate unchanged. */
 if(dm1m3_group(s,0,6)<0&&(!dm1cavern_wait_step_gate(s)||
    !dm1p_walk(s,fb,0,6,1)||!dm1wt_poison(s)))return 0;
 fprintf(stderr,"PRISONER actual contact floor%d,%d,d%d GT%u\n",s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);
 for(int wait=0;wait<64;wait++){
  if(!dm1wt_poison(s))return 0;
  for(int gi=33;gi<=37;gi++){if(gi==35)continue;int x,y;unsigned c;
   if(locate_group(s,gi,&x,&y,&c)!=3)return 0;
   if(abs(x-s->world.party.mapX)+abs(y-s->world.party.mapY)>3)continue;
   if(s->world.things->groups[gi].behavior==DM1_BEHAVIOR_ATTACK||s->world.things->groups[gi].behavior==DM1_BEHAVIOR_APPROACH){
    dm1prisoner_lured_group=gi;fprintf(stderr,"PRISONER actual sight contact C04%d pose%d,%d behavior%d party%d,%d GT%u\n",gi,x,y,s->world.things->groups[gi].behavior,s->world.party.mapX,s->world.party.mapY,s->world.gameTick);return 1;
   }
  }
  if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)return 0;
 }
 dm1p_frontier(s,0,3,1);return 0;
}
static int dm1prisoner_lure_walk(M11_GameViewState *s,unsigned char *fb,int x,int y,int d)
{
 for(int step=0;step<256&&!pose(s,3,x,y,d);step++){
  if(!dm1cavern_wait_step_gate(s)||!dm1wt_poison(s))return 0;
  int near=64;{int gi=dm1prisoner_lured_group;int gx,gy;unsigned c;if(locate_group(s,gi,&gx,&gy,&c)==3){int v=abs(gx-s->world.party.mapX)+abs(gy-s->world.party.mapY);if(v<near)near=v;}}
  if(near>2){int waited=0;for(;waited<64&&near>2;waited++){
   if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||!dm1wt_poison(s))return 0;
   near=64;{int gi=dm1prisoner_lured_group;int gx,gy;unsigned c;if(locate_group(s,gi,&gx,&gy,&c)==3){int v=abs(gx-s->world.party.mapX)+abs(gy-s->world.party.mapY);if(v<near)near=v;}}
  }if(near>2){dm1p_frontier(s,x,y,d);return 0;}}
  for(int h=0;h<3;h++)if(s->world.party.champions[h].hp.current<s->world.party.champions[h].hp.maximum/2&&s->world.things->potions[21].type==14)if(!dm1cavern_drink_ready_vi(s,fb,h))return 0;
  if(!dm1m3_walk_one(s,x,y,d,0)){dm1p_frontier(s,x,y,d);return 0;}
  if(!dm1m3_walk_one(s,x,y,d,1))return 0;
 }
 return pose(s,3,x,y,d);
}
static int dm1prisoner_east_corridor(M11_GameViewState *s,unsigned char *fb)
{
 if(!dm1wt_front_formation(s,fb)||!dm1prisoner_contact(s,fb))return 0;
 if(!dm1prisoner_lure_walk(s,fb,0,3,1))return 0;
 static const int north[][3]={{8,3,0},{8,2,1},{9,2,0},{9,1,1},{11,1,2},{11,4,3},{10,4,2},{10,6,3},{9,6,2},{9,8,2}};
 for(unsigned k=0;k<sizeof(north)/sizeof(north[0]);k++)if(!dm1prisoner_lure_walk(s,fb,north[k][0],north[k][1],north[k][2]))return 0;
 static const int ring[6][2]={{9,8},{10,8},{10,9},{9,9},{8,9},{8,8}};int clockwise=1;
 for(int decision=0;decision<256;decision++){
  if(!dm1cavern_wait_step_gate(s)||!dm1wt_poison(s))return 0;
  int contactPassedEastGate=1;{int gi=dm1prisoner_lured_group;int x,y;unsigned c;if(!dm1m3_live(s,gi)||locate_group(s,gi,&x,&y,&c)!=3)return 0;if(x<8||y<6)contactPassedEastGate=0;}
  if(contactPassedEastGate&&dm1m3_walk_one(s,0,5,2,0))break;
  int lx,ly;unsigned lc;if(locate_group(s,dm1prisoner_lured_group,&lx,&ly,&lc)!=3)return 0;
  int distance=abs(lx-s->world.party.mapX)+abs(ly-s->world.party.mapY);
  if(distance>2){if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||!dm1wt_poison(s))return 0;continue;}

  int at=-1;for(int k=0;k<6;k++)if(s->world.party.mapX==ring[k][0]&&s->world.party.mapY==ring[k][1])at=k;
  if(at<0)return 0;int next=(at+clockwise+6)%6;
  if(dm1m3_group(s,ring[next][0],ring[next][1])>=0){clockwise=-clockwise;next=(at+clockwise+6)%6;}
  if(dm1m3_group(s,ring[next][0],ring[next][1])>=0){dm1p_frontier(s,0,5,2);return 0;}
  if(!dm1m3_walk_one(s,ring[next][0],ring[next][1],0,1))return 0;

 }
 if(!dm1p_walk(s,fb,0,5,2)||!dm1p_walk(s,fb,0,6,1))return 0;
 for(int step=0;step<64&&s->world.party.mapX<6;step++){
  if(!dm1cavern_wait_step_gate(s)||!dm1wt_poison(s))return 0;
  int nx=s->world.party.mapX+1;if(dm1m3_group(s,nx,6)>=0){dm1p_frontier(s,6,6,1);return 0;}
  if(!dm1m3_walk_one(s,nx,6,1,1))return 0;
 }
 return pose(s,3,6,6,1);
}

#endif
