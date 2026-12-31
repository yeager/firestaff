/* Actual-input native map5 navigation for the Riddle Room.
 * Include after the verified map4 route. The planner changes only a local
 * projected Party; real movement gates and native C04 owners are reread
 * before each public input. No active TP, true open pit or stair is assumed
 * traversed by this local-room helper. */
#ifndef DM1_PC34_MAP5_NATIVE_NAVIGATION_REAL_H
#define DM1_PC34_MAP5_NATIVE_NAVIGATION_REAL_H
#define RR_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Riddle route: %s map%d:%d,%d,d%d GT%u HP%u/%u/%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);dm1m4_frontier(s);return 0;}}while(0)
static int dm1rr_one(M11_GameViewState *s,int gx,int gy,int gd,int execute)
{
 enum{SIDE=32,N=SIDE*SIDE*4};int q[N],prev[N],via[N],head=0,tail=0,goal=-1;
 static const int moves[6]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT,MOVE_TURN_RIGHT,MOVE_TURN_LEFT};
 static const M12_MenuInput inputs[6]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_TURN_RIGHT,M12_MENU_INPUT_TURN_LEFT};
 RR_REQUIRE(s->world.party.mapIndex==5,"local map5 planner requires the actual current map");
#define M4_NODE(x,y,d) (((((y)*32)+(x))<<2)|((d)&3))
 int start=M4_NODE(s->world.party.mapX,s->world.party.mapY,s->world.party.direction);for(int i=0;i<N;i++)prev[i]=-2;prev[start]=-1;q[tail++]=start;
 while(head<tail){int node=q[head++],d=node&3,x=(node>>2)%32,y=node>>7;struct PartyState_Compat p=s->world.party;p.mapX=x;p.mapY=y;p.direction=d;
  if(x==gx&&y==gy&&d==gd){goal=node;break;}
  for(int k=0;k<6;k++){struct MovementResult_Compat r;
   if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&p,moves[k],&r)||r.newMapIndex!=5)continue;
   if(k<4){unsigned char b=s->world.dungeon->tiles[5].squareData[r.newMapX*s->world.dungeon->maps[5].height+r.newMapY];int e=b>>5;
    if(e==DUNGEON_ELEMENT_STAIRS||(e==DUNGEON_ELEMENT_PIT&&(b&8)&&!(b&1))||(e==DUNGEON_ELEMENT_TELEPORTER&&(b&8))||dm1m4_group(s,5,r.newMapX,r.newMapY)>=0)continue;}
   int next=M4_NODE(r.newMapX,r.newMapY,r.newDirection);if(prev[next]==-2){prev[next]=node;via[next]=k;q[tail++]=next;}
  }
 }
 if(goal<0)return 0;if(goal==start||!execute)return 1;while(prev[goal]!=start)goal=prev[goal];int k=via[goal];struct MovementResult_Compat expected;
 RR_REQUIRE(F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&s->world.party,moves[k],&expected),"fresh actual edge remains admitted");
 RR_REQUIRE(M11_GameView_HandleInput(s,inputs[k])!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s)&&pose(s,5,expected.newMapX,expected.newMapY,expected.newDirection),"ordinary input reaches its actual edge; blocked input is never passage");
 return 1;
#undef M4_NODE
}
/* A creature can fill the only passage and stay there. Turn to it and strike
 * with the second champion's action row 0, by the same clicks a player uses. */
static int dm1rr_strike_blocker(M11_GameViewState *s,unsigned char *fb)
{
 static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
 for(int d=0;d<4;d++){
  int x=s->world.party.mapX+dx[d],y=s->world.party.mapY+dy[d];
  if(x<0||y<0||dm1m4_group(s,5,x,y)<0)continue;
  while((s->world.party.direction&3)!=d)
   RR_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_TURN_RIGHT)!=M11_GAME_INPUT_IGNORED&&dm1cavern_wait_step_gate(s),"turn to the creature in the passage");
  if(s->actionDisabledTicks[1])return 1;
  int zx,zy,w,h;
  if(M11_GameView_GetV1ActionIconCellZone(1,&zx,&zy,&w,&h)&&dm1heal_click(s,fb,zx+w/2,zy+h/2)&&
   M11_GameView_GetV1ActionMenuRowZone(0,&zx,&zy,&w,&h))(void)dm1heal_click(s,fb,zx+w/2,zy+h/2);
  return 1;
 }
 return 1;
}
static int dm1rr_walk(M11_GameViewState *s,int x,int y,int d)
{
 for(int n=0;n<256&&!pose(s,5,x,y,d);n++){
  RR_REQUIRE(dm1cavern_wait_step_gate(s)&&dm1wt_poison(s),"actual move gates age before fresh native-group replanning");
  /* Wait for a passing creature first, then fight for the passage. */
  static unsigned char fb[320*200];
  for(int wait=0;wait<2000&&!dm1rr_one(s,x,y,d,0);wait++)
   RR_REQUIRE((wait<60||dm1rr_strike_blocker(s,fb))&&M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"the party survives the wait for a free passage");
  RR_REQUIRE(dm1rr_one(s,x,y,d,0)&&dm1rr_one(s,x,y,d,1),"actual unobstructed native room edge, never a fabricated passage");
 }
 return pose(s,5,x,y,d);
}

#endif
