/* Natural PC34 continuation to the next source down stair. Replans against
 * live groups and uses ordinary M11 input; no party pose is installed. */
#ifndef DM1_PC34_FLOOR_DESCEND_REAL_H
#define DM1_PC34_FLOOR_DESCEND_REAL_H
#define FD_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Floor descent: %s map%d:%d,%d,d%d GT%u HP%u/%u/%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 0;}}while(0)
static void dm1fd_report_map7_frontier(M11_GameViewState *s)
{
 const struct DungeonMapDesc_Compat *map=&s->world.dungeon->maps[7];
 fprintf(stderr,"Map7 frontier size%dx%d\n",map->width,map->height);
 for(int y=0;y<map->height;y++){
  fprintf(stderr,"Map7 grid %02d ",y);
  for(int x=0;x<map->width;x++){
   unsigned char tile=s->world.dungeon->tiles[7].squareData[x*map->height+y];int e=(tile>>5)&7;
   fputc(e==DUNGEON_ELEMENT_WALL?'#':e==DUNGEON_ELEMENT_DOOR?'D':e==DUNGEON_ELEMENT_STAIRS?'S':e==DUNGEON_ELEMENT_PIT?'P':e==DUNGEON_ELEMENT_TELEPORTER?'T':'.',stderr);
  }
  fputc('\n',stderr);
 }
 for(int x=0;x<map->width;x++)for(int y=0;y<map->height;y++){
  unsigned char tile=s->world.dungeon->tiles[7].squareData[x*map->height+y];if(((tile>>5)&7)!=DUNGEON_ELEMENT_STAIRS)continue;
  struct PartyState_Compat p=s->world.party;struct StairsTransitionResult_Compat r;p.mapIndex=7;p.mapX=x;p.mapY=y;
  int ok=F0705_MOVEMENT_ResolveStairsTransition_Compat(s->world.dungeon,&p,&r);
  fprintf(stderr,"Map7 stair%d,%d flags%02x resolve%d up%d target%d:%d,%d,d%d\n",x,y,tile,ok,ok?r.stairUp:-1,ok?r.toMapIndex:-1,ok?r.newMapX:-1,ok?r.newMapY:-1,ok?r.newDirection:-1);
 }
 for(int gi=0;gi<s->world.things->groupCount;gi++)if(s->world.things->groups[gi].health[0]){
  int x,y;unsigned cells;if(locate_group(s,gi,&x,&y,&cells)==7)fprintf(stderr,"Map7 group%d at%d,%d type%d hp%u\n",gi,x,y,s->world.things->groups[gi].creatureType,s->world.things->groups[gi].health[0]);
 }
 for(int x=0;x<map->width;x++)for(int y=0;y<map->height;y++){
  unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,7,x,y);int guard=0;
  while(thing!=THING_NONE&&thing!=THING_ENDOFLIST&&guard++<128){
   if(THING_GET_TYPE(thing)!=THING_TYPE_GROUP)fprintf(stderr,"Map7 thing at%d,%d id%04x type%d index%d object%d subtype%d\n",x,y,thing,THING_GET_TYPE(thing),THING_GET_INDEX(thing),dm1_v1_dungeon_get_object_type_pc34(s->world.things,thing),dm1_v1_dungeon_get_object_subtype_pc34(s->world.things,thing));
   thing=F0512_DUNGEON_GetThingNext_Compat(s->world.things,thing);
  }
 }
}
static int dm1fd_plan_down_stair(M11_GameViewState *s,int fromMap,int toMap,int *firstAction,int *stairX,int *stairY)
{
 enum{SIDE=32,N=SIDE*SIDE*4};int q[N],prev[N],via[N],head=0,tail=0,goal=-1,gx=-1,gy=-1;
 static const int moves[6]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT,MOVE_TURN_RIGHT,MOVE_TURN_LEFT};
 if(fromMap<0||toMap<0||fromMap>=s->world.dungeon->header.mapCount||toMap>=s->world.dungeon->header.mapCount||s->world.party.mapIndex!=fromMap||s->world.dungeon->maps[fromMap].width>SIDE||s->world.dungeon->maps[fromMap].height>SIDE)return 0;
#define FD_NODE(x,y,d) (((((y)*SIDE)+(x))<<2)|((d)&3))
 for(int i=0;i<N;i++)prev[i]=-2;int start=FD_NODE(s->world.party.mapX,s->world.party.mapY,s->world.party.direction);prev[start]=-1;q[tail++]=start;
 while(head<tail&&goal<0){int node=q[head++],x=(node>>2)%SIDE,y=node>>7,d=node&3;struct PartyState_Compat p=s->world.party;p.mapIndex=fromMap;p.mapX=x;p.mapY=y;p.direction=d;
  struct MovementResult_Compat forward;struct PartyState_Compat on=p;struct StairsTransitionResult_Compat stairs;
  if(F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&on,MOVE_FORWARD,&forward)&&forward.newMapIndex==fromMap){unsigned char tile=s->world.dungeon->tiles[fromMap].squareData[forward.newMapX*s->world.dungeon->maps[fromMap].height+forward.newMapY];on.mapX=forward.newMapX;on.mapY=forward.newMapY;on.direction=forward.newDirection;if(((tile>>5)&7)==DUNGEON_ELEMENT_STAIRS&&dm1m4_group(s,fromMap,forward.newMapX,forward.newMapY)<0&&F0705_MOVEMENT_ResolveStairsTransition_Compat(s->world.dungeon,&on,&stairs)&&stairs.transitioned&&!stairs.stairUp&&stairs.fromMapIndex==fromMap&&stairs.toMapIndex==toMap&&stairs.newMapX>=0&&stairs.newMapY>=0&&stairs.newMapX<s->world.dungeon->maps[toMap].width&&stairs.newMapY<s->world.dungeon->maps[toMap].height&&dm1m4_group(s,toMap,stairs.newMapX,stairs.newMapY)<0){goal=node;gx=forward.newMapX;gy=forward.newMapY;break;}}
  for(int k=0;k<6;k++){
   struct MovementResult_Compat edge;struct PartyState_Compat step=p;
   if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&step,moves[k],&edge)||edge.newMapIndex!=fromMap)continue;
   int nx=edge.newMapX,ny=edge.newMapY,nd=edge.newDirection;
   if(k<4){
    if(nx<0||ny<0||nx>=s->world.dungeon->maps[fromMap].width||ny>=s->world.dungeon->maps[fromMap].height)continue;
    unsigned char tile=s->world.dungeon->tiles[fromMap].squareData[nx*s->world.dungeon->maps[fromMap].height+ny];int element=(tile>>5)&7;
    if(dm1m4_group(s,fromMap,nx,ny)>=0)continue;
    step.mapX=nx;step.mapY=ny;step.direction=nd;struct PostMoveResolution_Compat post;
    if(!F0704_MOVEMENT_ResolvePostMoveEnvironment_Compat(s->world.dungeon,s->world.things,&step,s->world.gameTick,&post))continue;
    if(element==DUNGEON_ELEMENT_STAIRS||(element==DUNGEON_ELEMENT_PIT&&(tile&8)&&!(tile&1))||post.finalMapIndex!=fromMap||dm1m4_group(s,fromMap,post.finalMapX,post.finalMapY)>=0)continue;
    nx=post.finalMapX;ny=post.finalMapY;nd=post.finalDirection;
   }
   int next=FD_NODE(nx,ny,nd);if(prev[next]==-2){prev[next]=node;via[next]=k;q[tail++]=next;}
  }
  if(goal>=0)break;
 }
 if(goal<0){if(fromMap==7)dm1fd_report_map7_frontier(s);return 0;}int count=0,route[N];while(prev[goal]>=0){route[count++]=via[goal];goal=prev[goal];}*firstAction=count?route[count-1]:-1;*stairX=gx;*stairY=gy;return 1;
#undef FD_NODE
}
static int dm1fd_plan_square(M11_GameViewState *s,int map,int goalX,int goalY,int *firstAction)
{
 enum{SIDE=32,N=SIDE*SIDE*4};int q[N],prev[N],via[N],head=0,tail=0,goal=-1;
 static const int moves[6]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT,MOVE_TURN_RIGHT,MOVE_TURN_LEFT};
 if(map<0||map>=s->world.dungeon->header.mapCount||s->world.party.mapIndex!=map||s->world.dungeon->maps[map].width>SIDE||s->world.dungeon->maps[map].height>SIDE||goalX<0||goalY<0||goalX>=s->world.dungeon->maps[map].width||goalY>=s->world.dungeon->maps[map].height)return 0;
#define FDS_NODE(x,y,d) (((((y)*SIDE)+(x))<<2)|((d)&3))
 for(int i=0;i<N;i++)prev[i]=-2;int start=FDS_NODE(s->world.party.mapX,s->world.party.mapY,s->world.party.direction);prev[start]=-1;q[tail++]=start;
 while(head<tail&&goal<0){int node=q[head++],x=(node>>2)%SIDE,y=node>>7,d=node&3;struct PartyState_Compat p=s->world.party;p.mapIndex=map;p.mapX=x;p.mapY=y;p.direction=d;if(x==goalX&&y==goalY){goal=node;break;}
  for(int k=0;k<6;k++){struct MovementResult_Compat edge;struct PartyState_Compat step=p;if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&step,moves[k],&edge)||edge.newMapIndex!=map)continue;int nx=edge.newMapX,ny=edge.newMapY,nd=edge.newDirection;if(k<4){if(nx<0||ny<0||nx>=s->world.dungeon->maps[map].width||ny>=s->world.dungeon->maps[map].height)continue;unsigned char tile=s->world.dungeon->tiles[map].squareData[nx*s->world.dungeon->maps[map].height+ny];int element=(tile>>5)&7;if(element==DUNGEON_ELEMENT_STAIRS||(element==DUNGEON_ELEMENT_PIT&&(tile&8)&&!(tile&1))||dm1m4_group(s,map,nx,ny)>=0)continue;step.mapX=nx;step.mapY=ny;step.direction=nd;struct PostMoveResolution_Compat post;if(!F0704_MOVEMENT_ResolvePostMoveEnvironment_Compat(s->world.dungeon,s->world.things,&step,s->world.gameTick,&post)||post.finalMapIndex!=map||dm1m4_group(s,map,post.finalMapX,post.finalMapY)>=0)continue;nx=post.finalMapX;ny=post.finalMapY;nd=post.finalDirection;}int next=FDS_NODE(nx,ny,nd);if(prev[next]==-2){prev[next]=node;via[next]=k;q[tail++]=next;}}
 }
 if(goal<0)return 0;int count=0,route[N];while(prev[goal]>=0){route[count++]=via[goal];goal=prev[goal];}*firstAction=count?route[count-1]:-1;return 1;
#undef FDS_NODE
}
static int dm1fd_walk_to_square(M11_GameViewState *s,int map,int x,int y)
{
 static const int moves[6]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT,MOVE_TURN_RIGHT,MOVE_TURN_LEFT};
 static const M12_MenuInput inputs[6]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_TURN_RIGHT,M12_MENU_INPUT_TURN_LEFT};
 for(int n=0;n<512&&(s->world.party.mapIndex!=map||s->world.party.mapX!=x||s->world.party.mapY!=y);n++){
  if(!dm1cavern_wait_step_gate(s)||!dm1wt_poison(s))return 0;int action=-1;if(!dm1fd_plan_square(s,map,x,y,&action))return 0;if(action<0)break;
  struct MovementResult_Compat edge;struct PartyState_Compat p=s->world.party;if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&p,moves[action],&edge)||edge.newMapIndex!=map)return 0;int nx=edge.newMapX,ny=edge.newMapY,nd=edge.newDirection;
  if(action<4){p.mapX=nx;p.mapY=ny;p.direction=nd;struct PostMoveResolution_Compat post;if(!F0704_MOVEMENT_ResolvePostMoveEnvironment_Compat(s->world.dungeon,s->world.things,&p,s->world.gameTick,&post)||post.finalMapIndex!=map)return 0;nx=post.finalMapX;ny=post.finalMapY;nd=post.finalDirection;}
  uint32_t tick=s->world.gameTick;if(M11_GameView_HandleInput(s,inputs[action])==M11_GAME_INPUT_IGNORED||s->world.gameTick!=tick+1||!pose(s,map,nx,ny,nd)||!dm1wt_poison(s))return 0;
 }
 return s->world.party.mapIndex==map&&s->world.party.mapX==x&&s->world.party.mapY==y;
}
static int dm1_pc34_map7_solid_key_real(M11_GameViewState *s,unsigned char *fb)
{
 int x=-1,y=-1;unsigned short key=THING_NONE;
 FD_REQUIRE(s->world.party.mapIndex==7&&dm1wt_poison(s),"the original party is alive on published level 8 before its Solid key route");
 for(int xx=0;xx<s->world.dungeon->maps[7].width;xx++)for(int yy=0;yy<s->world.dungeon->maps[7].height;yy++){
  unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,7,xx,yy);int guard=0;
  while(t!=THING_NONE&&t!=THING_ENDOFLIST&&guard++<128){if(THING_GET_TYPE(t)!=THING_TYPE_GROUP&&M11_GameView_GetObjectIconIndexForThing(s,t)==178){key=t;x=xx;y=yy;}t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t);}
 }
 FD_REQUIRE(key!=THING_NONE&&dm1cavern_owners(s,key)==1,"the loaded original map7 contains one uniquely owned Solid178 floor item");
 FD_REQUIRE(dm1fd_walk_to_square(s,7,x,y)&&chain_has(s,7,x,y,key),"ordinary source movement reaches the actual Solid-key floor square without stepping through pits or live groups");
 FD_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM)!=M11_GAME_INPUT_IGNORED&&(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==(key&0x3fff)&&!chain_has(s,7,x,y,key)&&dm1gem_store(s,fb)&&dm1cavern_owners(s,key)==1,"ordinary pickup and inventory input transfer the same original Solid key to one carried owner");
 fprintf(stderr,"Map7 actual Solid178 Thing%04x collected at%d,%d GT%u\n",key,x,y,s->world.gameTick);return 1;
}
static int dm1_pc34_floor_descend_real(M11_GameViewState *s,int fromMap)
{
 static const int moves[6]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT,MOVE_TURN_RIGHT,MOVE_TURN_LEFT};
 static const M12_MenuInput inputs[6]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_TURN_RIGHT,M12_MENU_INPUT_TURN_LEFT};
 int toMap=fromMap+1,action=-1,stairX=-1,stairY=-1,routeInputs=0;
 for(int n=0;n<512;n++){
  FD_REQUIRE(s->world.party.mapIndex==fromMap&&dm1cavern_wait_step_gate(s)&&dm1wt_poison(s),"native floor gates and party poison stay live while replanning against actual groups");
  FD_REQUIRE(dm1fd_plan_down_stair(s,fromMap,toMap,&action,&stairX,&stairY),"source F0154/F0155 data and ordinary movement expose a reachable down stair to the next map");if(action<0)break;
  struct MovementResult_Compat edge;struct PartyState_Compat p=s->world.party;uint32_t tick=s->world.gameTick;
  FD_REQUIRE(F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&p,moves[action],&edge)&&edge.newMapIndex==fromMap,"the freshly planned native floor edge remains available");
  int x=edge.newMapX,y=edge.newMapY,d=edge.newDirection;if(action<4){p.mapX=x;p.mapY=y;p.direction=d;struct PostMoveResolution_Compat post;FD_REQUIRE(F0704_MOVEMENT_ResolvePostMoveEnvironment_Compat(s->world.dungeon,s->world.things,&p,s->world.gameTick,&post)&&post.finalMapIndex==fromMap,"source F0267 keeps ordinary movement on this floor route edge");x=post.finalMapX;y=post.finalMapY;d=post.finalDirection;}
  FD_REQUIRE(M11_GameView_HandleInput(s,inputs[action])!=M11_GAME_INPUT_IGNORED&&s->world.gameTick==tick+1&&pose(s,fromMap,x,y,d)&&dm1wt_poison(s),"one ordinary M11 movement or turn reaches the replanned floor edge");routeInputs++;
 }
 FD_REQUIRE(action<0,"the party reaches the natural approach to the real down-stair tile without installing a pose");
 struct PartyState_Compat p=s->world.party;struct MovementResult_Compat edge;struct StairsTransitionResult_Compat stairs;
 FD_REQUIRE(F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&p,MOVE_FORWARD,&edge)&&edge.newMapIndex==fromMap&&edge.newMapX==stairX&&edge.newMapY==stairY,"the actual final forward edge enters the discovered stair");
 p.mapX=edge.newMapX;p.mapY=edge.newMapY;p.direction=edge.newDirection;FD_REQUIRE(F0705_MOVEMENT_ResolveStairsTransition_Compat(s->world.dungeon,&p,&stairs)&&stairs.transitioned&&!stairs.stairUp&&stairs.fromMapIndex==fromMap&&stairs.toMapIndex==toMap,"source F0154/F0155 resolves the discovered down stair into the next map");
 unsigned char cells[3],directions[3];int delta=(stairs.newDirection+4-s->world.party.direction)&3;for(int h=0;h<3;h++){cells[h]=s->world.party.champions[h].cell;directions[h]=s->world.party.champions[h].direction;}unsigned tick=s->world.gameTick;FD_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED&&pose(s,toMap,stairs.newMapX,stairs.newMapY,stairs.newDirection)&&s->world.gameTick==tick+1&&s->world.partyMapIndex==toMap&&s->world.newPartyMapIndex==-1&&dm1wt_poison(s),"ordinary stair input performs the genuine next-map handoff with all heroes alive");for(int h=0;h<3;h++)FD_REQUIRE(s->world.party.champions[h].cell==((cells[h]+delta)&3)&&s->world.party.champions[h].direction==((directions[h]+delta)&3),"source F0284 rotates every actual champion cell and direction at the stair");
 int groups=0;for(int gi=0;gi<s->world.things->groupCount;gi++)if(s->world.things->groups[gi].health[0]&&locate_group(s,gi,NULL,NULL,NULL)==toMap)groups++;
 fprintf(stderr,"Map%d actual native arrival from map%d stair%d,%d at%d,%d,d%d GT%u ordinaryRouteInputs%d initialLiveGroups%d\n",toMap,fromMap,stairX,stairY,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,routeInputs,groups);return 1;
}
#undef FD_REQUIRE
#endif
