/* Continue the natural PC34 campaign from original map6 (published level 7)
 * through whichever source stair is reachable next to original map7. */
#ifndef DM1_PC34_MAP6_DESCEND_REAL_H
#define DM1_PC34_MAP6_DESCEND_REAL_H
#define M6D_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Map6 descent: %s map%d:%d,%d,d%d GT%u HP%u/%u/%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 0;}}while(0)
static int dm1m6_plan_down_stair(M11_GameViewState *s,int *firstAction,int *stairX,int *stairY)
{
 enum{SIDE=32,N=SIDE*SIDE*4};int q[N],prev[N],via[N],head=0,tail=0,goal=-1,gx=-1,gy=-1;
 static const int moves[6]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT,MOVE_TURN_RIGHT,MOVE_TURN_LEFT};
 M6D_REQUIRE(s->world.party.mapIndex==6,"the source staircase planner starts on original map6");
#define M6D_NODE(x,y,d) (((((y)*SIDE)+(x))<<2)|((d)&3))
 for(int i=0;i<N;i++)prev[i]=-2;int start=M6D_NODE(s->world.party.mapX,s->world.party.mapY,s->world.party.direction);prev[start]=-1;q[tail++]=start;
 while(head<tail&&goal<0){int node=q[head++],x=(node>>2)%SIDE,y=node>>7,d=node&3;struct PartyState_Compat p=s->world.party;p.mapIndex=6;p.mapX=x;p.mapY=y;p.direction=d;
  struct MovementResult_Compat forward;struct PartyState_Compat on=p;struct StairsTransitionResult_Compat stairs;
  if(F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&on,MOVE_FORWARD,&forward)&&forward.newMapIndex==6){unsigned char tile=s->world.dungeon->tiles[6].squareData[forward.newMapX*s->world.dungeon->maps[6].height+forward.newMapY];on.mapX=forward.newMapX;on.mapY=forward.newMapY;on.direction=forward.newDirection;if(((tile>>5)&7)==DUNGEON_ELEMENT_STAIRS&&dm1m4_group(s,6,forward.newMapX,forward.newMapY)<0&&F0705_MOVEMENT_ResolveStairsTransition_Compat(s->world.dungeon,&on,&stairs)&&stairs.transitioned&&!stairs.stairUp&&stairs.fromMapIndex==6&&stairs.toMapIndex==7&&stairs.newMapX>=0&&stairs.newMapY>=0&&stairs.newMapX<s->world.dungeon->maps[7].width&&stairs.newMapY<s->world.dungeon->maps[7].height&&dm1m4_group(s,7,stairs.newMapX,stairs.newMapY)<0){goal=node;gx=forward.newMapX;gy=forward.newMapY;break;}}
  for(int k=0;k<6;k++){struct MovementResult_Compat edge;struct PartyState_Compat step=p;if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&step,moves[k],&edge)||edge.newMapIndex!=6)continue;int nx=edge.newMapX,ny=edge.newMapY,nd=edge.newDirection;if(k<4){if(nx<0||ny<0||nx>=s->world.dungeon->maps[6].width||ny>=s->world.dungeon->maps[6].height)continue;unsigned char tile=s->world.dungeon->tiles[6].squareData[nx*s->world.dungeon->maps[6].height+ny];int element=(tile>>5)&7;if(element==DUNGEON_ELEMENT_STAIRS||(element==DUNGEON_ELEMENT_PIT&&(tile&8)&&!(tile&1))||dm1m4_group(s,6,nx,ny)>=0)continue;step.mapX=nx;step.mapY=ny;step.direction=nd;struct PostMoveResolution_Compat post;if(!F0704_MOVEMENT_ResolvePostMoveEnvironment_Compat(s->world.dungeon,s->world.things,&step,s->world.gameTick,&post)||post.finalMapIndex!=6||dm1m4_group(s,6,post.finalMapX,post.finalMapY)>=0)continue;nx=post.finalMapX;ny=post.finalMapY;nd=post.finalDirection;}int next=M6D_NODE(nx,ny,nd);if(prev[next]==-2){prev[next]=node;via[next]=k;q[tail++]=next;}}
 }
 if(goal<0)return 0;int count=0,route[N];while(prev[goal]>=0){route[count++]=via[goal];goal=prev[goal];}*firstAction=count?route[count-1]:-1;*stairX=gx;*stairY=gy;return 1;
#undef M6D_NODE
}
static int dm1_pc34_map6_descend_real(M11_GameViewState *s)
{
 static const M12_MenuInput inputs[6]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_TURN_RIGHT,M12_MENU_INPUT_TURN_LEFT};
 int action=-1,stairX=-1,stairY=-1,routeInputs=0;
 for(int n=0;n<512;n++){
  M6D_REQUIRE(s->world.party.mapIndex==6&&dm1cavern_wait_step_gate(s)&&dm1wt_poison(s),"native map6 gates and party poison stay live while replanning against actual groups");
  M6D_REQUIRE(dm1m6_plan_down_stair(s,&action,&stairX,&stairY),"source F0154/F0155 map6 data and ordinary movement expose a reachable down stair to map7");
  if(action<0)break;
  struct MovementResult_Compat edge;struct PartyState_Compat p=s->world.party;uint32_t tick=s->world.gameTick;
  M6D_REQUIRE(F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&p,(int[]){MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT,MOVE_TURN_RIGHT,MOVE_TURN_LEFT}[action],&edge)&&edge.newMapIndex==6,"the freshly planned native map6 edge remains available");
  int x=edge.newMapX,y=edge.newMapY,d=edge.newDirection;if(action<4){p.mapX=x;p.mapY=y;p.direction=d;struct PostMoveResolution_Compat post;M6D_REQUIRE(F0704_MOVEMENT_ResolvePostMoveEnvironment_Compat(s->world.dungeon,s->world.things,&p,s->world.gameTick,&post)&&post.finalMapIndex==6,"source F0267 keeps movement on this map6 route edge");x=post.finalMapX;y=post.finalMapY;d=post.finalDirection;}
  M6D_REQUIRE(M11_GameView_HandleInput(s,inputs[action])!=M11_GAME_INPUT_IGNORED&&s->world.gameTick==tick+1&&pose(s,6,x,y,d)&&dm1wt_poison(s),"one ordinary M11 movement or turn reaches the replanned map6 edge");routeInputs++;
 }
 M6D_REQUIRE(action<0,"the party reaches the natural approach to the real down-stair tile without installing a pose");
 struct PartyState_Compat p=s->world.party;struct MovementResult_Compat edge;struct StairsTransitionResult_Compat stairs;
 M6D_REQUIRE(F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&p,MOVE_FORWARD,&edge)&&edge.newMapIndex==6&&edge.newMapX==stairX&&edge.newMapY==stairY,"the actual final forward edge enters the discovered stair");
 p.mapX=edge.newMapX;p.mapY=edge.newMapY;p.direction=edge.newDirection;M6D_REQUIRE(F0705_MOVEMENT_ResolveStairsTransition_Compat(s->world.dungeon,&p,&stairs)&&stairs.transitioned&&!stairs.stairUp&&stairs.fromMapIndex==6&&stairs.toMapIndex==7,"source F0154/F0155 resolves the discovered map6 stair into original map7");
 unsigned char cells[3],directions[3];int delta=(stairs.newDirection+4-s->world.party.direction)&3;for(int h=0;h<3;h++){cells[h]=s->world.party.champions[h].cell;directions[h]=s->world.party.champions[h].direction;}unsigned tick=s->world.gameTick;M6D_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED&&pose(s,7,stairs.newMapX,stairs.newMapY,stairs.newDirection)&&s->world.gameTick==tick+1&&s->world.partyMapIndex==7&&s->world.newPartyMapIndex==-1&&dm1wt_poison(s),"ordinary stair input performs the genuine map6 to map7 handoff with all heroes alive");for(int h=0;h<3;h++)M6D_REQUIRE(s->world.party.champions[h].cell==((cells[h]+delta)&3)&&s->world.party.champions[h].direction==((directions[h]+delta)&3),"source F0284 rotates every actual champion cell and direction at the map6 stair");
 int groups=0;for(int gi=0;gi<s->world.things->groupCount;gi++)if(s->world.things->groups[gi].health[0]&&locate_group(s,gi,NULL,NULL,NULL)==7)groups++;
 fprintf(stderr,"Map7 actual native arrival from map6 stair%d,%d at%d,%d,d%d GT%u ordinaryRouteInputs%d initialLiveGroups%d\n",stairX,stairY,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,routeInputs,groups);
 return 1;
}
#undef M6D_REQUIRE
#endif
