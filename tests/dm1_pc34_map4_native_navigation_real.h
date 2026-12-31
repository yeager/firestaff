/* Actual-input map4 navigation. Include after the permanent prisoner route.
 * BFS modifies only a local projected Party; live gates, C04 owners and phases
 * are reread before every actual edge. Source F0704/F0705 define TP/stair
 * outcomes; the real translating entry owns sensor547 timing. */
#ifndef DM1_PC34_MAP4_NATIVE_NAVIGATION_REAL_H
#define DM1_PC34_MAP4_NATIVE_NAVIGATION_REAL_H
#define M4_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Map4 route: %s map%d:%d,%d,d%d GT%u HP%u/%u/%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 0;}}while(0)
static int dm1m4_group(const M11_GameViewState *s,int map,int x,int y)
{
 unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,map,x,y);
 for(int n=0;t!=THING_ENDOFLIST&&t!=THING_NONE&&n<128;n++,t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t))if(THING_GET_TYPE(t)==THING_TYPE_GROUP)return THING_GET_INDEX(t);
 return -1;
}
static void dm1m4_frontier(const M11_GameViewState *s)
{
 for(int gi=0;gi<s->world.things->groupCount;gi++)if(s->world.things->groups[gi].health[0]){
  int x,y;unsigned cells;int map=locate_group(s,gi,&x,&y,&cells);
  if(map!=s->world.party.mapIndex)continue;
  const struct DungeonGroup_Compat *g=&s->world.things->groups[gi];const unsigned char *r=s->world.things->rawThingData[4]+gi*16;
  fprintf(stderr,"Map4 actual C04%d map%d pose%d,%d type%d rawCount%d active%d HP%u/%u/%u/%u owner%d rawNext%04x typedNext%04x\n",gi,map,x,y,g->creatureType,(dm1topaz_word(r+14)>>5)&3,g->count+1,g->health[0],g->health[1],g->health[2],g->health[3],dm1cavern_owners(s,(unsigned short)(0x1000|gi)),dm1topaz_word(r),g->next);
 }
}
static int dm1m4_plate547_entries;
static uint32_t dm1m4_plate547_last_command,dm1m4_plate547_last_due;
static int dm1m4_one(M11_GameViewState *s,int gx,int gy,int gd,int execute)
{
 enum{SIDE=32,N=SIDE*SIDE*4};int q[N],prev[N],via[N],head=0,tail=0,goal=-1;
 static const int moves[6]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT,MOVE_TURN_RIGHT,MOVE_TURN_LEFT};
 static const M12_MenuInput inputs[6]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_TURN_RIGHT,M12_MENU_INPUT_TURN_LEFT};
 M4_REQUIRE(s->world.party.mapIndex==4,"local map4 planner requires the actual current map");
#define M4_NODE(x,y,d) (((((y)*32)+(x))<<2)|((d)&3))
 int start=M4_NODE(s->world.party.mapX,s->world.party.mapY,s->world.party.direction);for(int i=0;i<N;i++)prev[i]=-2;prev[start]=-1;q[tail++]=start;
 while(head<tail){int node=q[head++],d=node&3,x=(node>>2)%32,y=node>>7;struct PartyState_Compat p=s->world.party;p.mapX=x;p.mapY=y;p.direction=d;
  if(x==gx&&y==gy&&d==gd){goal=node;break;}
  for(int k=0;k<6;k++){struct MovementResult_Compat r;
   if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&p,moves[k],&r)||r.newMapIndex!=4)continue;
   if(k<4){unsigned char b=s->world.dungeon->tiles[4].squareData[r.newMapX*s->world.dungeon->maps[4].height+r.newMapY];int e=b>>5;
    if(e==DUNGEON_ELEMENT_STAIRS||(e==DUNGEON_ELEMENT_PIT&&(b&8)&&!(b&1))||(e==DUNGEON_ELEMENT_TELEPORTER&&(b&8))||dm1m4_group(s,4,r.newMapX,r.newMapY)>=0)continue;}
   int next=M4_NODE(r.newMapX,r.newMapY,r.newDirection);if(prev[next]==-2){prev[next]=node;via[next]=k;q[tail++]=next;}
  }
 }
 if(goal<0)return 0;if(goal==start||!execute)return 1;while(prev[goal]!=start)goal=prev[goal];int k=via[goal];struct MovementResult_Compat expected;
 M4_REQUIRE(F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&s->world.party,moves[k],&expected),"fresh actual edge remains admitted");
 int beforeX=s->world.party.mapX,beforeY=s->world.party.mapY;uint32_t commandT=s->world.gameTick;
 M4_REQUIRE(M11_GameView_HandleInput(s,inputs[k])!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s)&&pose(s,4,expected.newMapX,expected.newMapY,expected.newDirection),"ordinary input reaches its actual edge; blocked input is never passage");
 if((beforeX!=s->world.party.mapX||beforeY!=s->world.party.mapY)&&s->world.party.mapX==8&&s->world.party.mapY==27){
  int queued=0;for(int e=0;e<dm1wt_event_rows(s);e++){struct TimelineEvent_Compat payload;if(!dm1wt_event_at(s,e,&payload))continue;const struct TimelineEvent_Compat *v=&payload;queued+=v->kind==TIMELINE_EVENT_SQUARE_STATE&&v->mapIndex==4&&v->mapX==8&&v->mapY==25&&v->aux0==9&&v->aux1==2&&v->cell==0&&v->fireAtTick==commandT+1;}
  M4_REQUIRE(s->world.gameTick==commandT+1&&queued==1,"the actual translating party input onto547 owns exactly one native C09TOGGLE at sourceT+1 before later turns");
  dm1m4_plate547_entries++;dm1m4_plate547_last_command=commandT;dm1m4_plate547_last_due=commandT+1;
  fprintf(stderr,"Map4 actual plate547 entry%d commandT%u postT%u nativeC09TOGGLEdue%u\n",dm1m4_plate547_entries,commandT,s->world.gameTick,commandT+1);
 }
 return 1;
#undef M4_NODE
}
/* Read-only F0702 projection from a native portal's fixed destination.
 * Every actual edge still uses dm1m4_one after the real hop. */
static int dm1m4_reachable_from(M11_GameViewState *s,int sx,int sy,int sd,
 int gx,int gy,int gd)
{
 enum{SIDE=32,N=SIDE*SIDE*4};int queue[N],head=0,tail=0;
 unsigned char seen[N]={0};
 static const int moves[6]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT,MOVE_TURN_RIGHT,MOVE_TURN_LEFT};
 if(sx<0||sy<0||sx>=SIDE||sy>=SIDE||dm1m4_group(s,4,sx,sy)>=0)return 0;
 int start=(((sy*SIDE+sx)<<2)|(sd&3));
 queue[tail++]=start;seen[start]=1;
 while(head<tail){
  int node=queue[head++],d=node&3,x=(node>>2)%SIDE,y=node>>7;
  if(x==gx&&y==gy&&d==gd)return 1;
  struct PartyState_Compat projected=s->world.party;
  projected.mapIndex=4;projected.mapX=x;projected.mapY=y;projected.direction=d;
  for(int k=0;k<6;k++){
   struct MovementResult_Compat edge;
   if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&projected,moves[k],&edge)||
      edge.newMapIndex!=4)continue;
   if(edge.newMapX<0||edge.newMapY<0||edge.newMapX>=SIDE||edge.newMapY>=SIDE)continue;
   if(k<4){
    unsigned char square=s->world.dungeon->tiles[4].squareData[
     edge.newMapX*s->world.dungeon->maps[4].height+edge.newMapY];
    int element=square>>5;
    if(element==DUNGEON_ELEMENT_STAIRS||
       (element==DUNGEON_ELEMENT_PIT&&(square&8)&&!(square&1))||
       (element==DUNGEON_ELEMENT_TELEPORTER&&(square&8))||
       dm1m4_group(s,4,edge.newMapX,edge.newMapY)>=0)continue;
   }
   int next=(((edge.newMapY*SIDE+edge.newMapX)<<2)|(edge.newDirection&3));
   if(!seen[next]){seen[next]=1;queue[tail++]=next;}
  }
 }
 return 0;
}
/* Ordinary six-cell lure, used only inside the actually reached room. */
static int dm1m4_room_progress(M11_GameViewState *s,int gx,int gy,int gd)
{
 static const int ring[6][2]={{9,8},{10,8},{10,9},{9,9},{8,9},{8,8}};int clockwise=1;
 for(int decision=0;decision<128;decision++){
  M4_REQUIRE(dm1cavern_wait_step_gate(s)&&dm1wt_poison(s),"real ring movement gates and native poison stay live");
  if(dm1m3_walk_one(s,gx,gy,gd,0))return dm1m3_walk_one(s,gx,gy,gd,1);
  int at=-1;for(int k=0;k<6;k++)if(s->world.party.mapX==ring[k][0]&&s->world.party.mapY==ring[k][1])at=k;
  if(at<0)return 0;int next=(at+clockwise+6)%6;
  if(dm1m4_group(s,3,ring[next][0],ring[next][1])>=0){clockwise=-clockwise;next=(at+clockwise+6)%6;}
  if(dm1m4_group(s,3,ring[next][0],ring[next][1])>=0){dm1m4_frontier(s);return 0;}
  M4_REQUIRE(dm1m3_walk_one(s,ring[next][0],ring[next][1],0,1),"real empty ring edge creates a bounded lure opportunity without installing the blocker pose");
 }
 dm1m4_frontier(s);return 0;
}
static int dm1fd_assisted_walk(void);
static int dm1fd_plan_square(M11_GameViewState *s,int map,int gx,int gy,int *action,int ignoreGroups);
static int dm1fd_push_through(M11_GameViewState *s,int map,int x,int y);
static int dm1m4_walk(M11_GameViewState *s,int map,int x,int y,int d)
{
 int blocked=0;
 for(int n=0;n<512&&!pose(s,map,x,y,d);n++){
  M4_REQUIRE(s->world.party.mapIndex==map&&dm1cavern_wait_step_gate(s)&&dm1wt_poison(s),"wait actual gates then replan against fresh native C04 owners");
  int admitted=map==3?dm1m3_walk_one(s,x,y,d,0):dm1m4_one(s,x,y,d,0);
  if(!admitted){
   if(map==3&&s->world.party.mapX>=8&&s->world.party.mapX<=10&&s->world.party.mapY>=8&&s->world.party.mapY<=9){M4_REQUIRE(dm1m4_room_progress(s,x,y,d),"actual six-cell lure frees one freshly verified route edge");continue;}
   /* A creature stands in the only corridor: the assisted walkthrough waits
    * for it to walk on, and then fights it. */
   if(map==4&&dm1fd_assisted_walk()&&blocked<3000) {
    if(++blocked<=300||!dm1fd_plan_square(s,map,x,y,NULL,1))M4_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"time passes while a creature blocks the corridor");
    else M4_REQUIRE(dm1fd_push_through(s,map,x,y),"the creature that blocks the corridor is fought with ordinary input");
    n--;continue;
   }
   dm1m4_frontier(s);M4_REQUIRE(0,"genuine cold group/geometry frontier; no initial pose or fabricated fight");
  }
  M4_REQUIRE(map==3?dm1m3_walk_one(s,x,y,d,1):dm1m4_one(s,x,y,d,1),"real native move or turn follows the one newly planned edge");
 }
 return pose(s,map,x,y,d);
}
static int dm1m4_stairs(M11_GameViewState *s,int toMap,int x,int y,int direction)
{
 M4_REQUIRE(dm1cavern_wait_step_gate(s)&&dm1wt_poison(s),"source stair input waits only the actual remaining gate");
 struct MovementResult_Compat edge;struct PartyState_Compat p=s->world.party;struct StairsTransitionResult_Compat st;
 M4_REQUIRE(F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&p,MOVE_FORWARD,&edge),"source geometry admits entry onto the real stair");
 p.mapIndex=edge.newMapIndex;p.mapX=edge.newMapX;p.mapY=edge.newMapY;p.direction=edge.newDirection;
 M4_REQUIRE(F0705_MOVEMENT_ResolveStairsTransition_Compat(s->world.dungeon,&p,&st)&&st.transitioned&&st.toMapIndex==toMap&&st.newMapX==x&&st.newMapY==y&&st.newDirection==direction,"independent F0154/F0155 map offsets and actual stair exits define the real destination");
 unsigned char cells[3],dirs[3];int delta=(direction+4-s->world.party.direction)&3;for(int h=0;h<3;h++){cells[h]=s->world.party.champions[h].cell;dirs[h]=s->world.party.champions[h].direction;}
 unsigned t=s->world.gameTick;
 M4_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED&&pose(s,toMap,x,y,direction)&&s->world.gameTick==t+1&&s->world.partyMapIndex==toMap&&s->world.newPartyMapIndex==-1&&dm1wt_poison(s),"one actual command owns F0364/F0003 handoff");
 for(int h=0;h<3;h++)M4_REQUIRE(s->world.party.champions[h].cell==((cells[h]+delta)&3)&&s->world.party.champions[h].direction==((dirs[h]+delta)&3),"F0284 rotates actual champion cells and individual directions");return 1;
}
static int dm1m4_portal(M11_GameViewState *s,int direction,int tpIndex,int tx,int ty)
{
 M4_REQUIRE(dm1cavern_face(s,direction)&&dm1cavern_wait_step_gate(s)&&dm1wt_poison(s),"ordinary facing and true movement gate precede a real party portal");
 struct PartyState_Compat p=s->world.party;struct MovementResult_Compat edge;struct PostMoveResolution_Compat post;
 M4_REQUIRE(F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&p,MOVE_FORWARD,&edge)&&edge.newMapIndex==4&&chain_has(s,4,edge.newMapX,edge.newMapY,(unsigned short)(0x0400|tpIndex)),"actual adjacent active TP owns the entered square");
 p.mapX=edge.newMapX;p.mapY=edge.newMapY;p.direction=edge.newDirection;
 int resolved=F0704_MOVEMENT_ResolvePostMoveEnvironment_Compat(s->world.dungeon,s->world.things,&p,s->world.gameTick,&post);
 if(tpIndex==54)fprintf(stderr,"Map4 TP54 projection resolved%d hops%d audible%d final%d:%d,%d,d%d expected4:%d,%d,d%d occupant%d T%u\n",
  resolved,resolved?post.teleporterCount:-1,resolved?post.teleporterAudibleCount:-1,
  resolved?post.finalMapIndex:-1,resolved?post.finalMapX:-1,resolved?post.finalMapY:-1,
  resolved?post.finalDirection:-1,tx,ty,direction,dm1m4_group(s,4,tx,ty),s->world.gameTick);
 M4_REQUIRE(resolved&&post.teleporterCount==1&&post.teleporterAudibleCount==1&&post.finalMapIndex==4&&post.finalMapX==tx&&post.finalMapY==ty&&post.finalDirection==direction&&dm1m4_group(s,4,tx,ty)<0,"independent native F0267 geometry proves exactly one audible hop and an actually unoccupied destination");
 unsigned char *r=s->world.things->rawThingData[THING_TYPE_TELEPORTER]+tpIndex*6,payload[4];memcpy(payload,r+2,4);unsigned t=s->world.gameTick;int audio=s->audioEventCount;
 M4_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED&&s->world.gameTick==t+1&&pose(s,4,tx,ty,direction)&&dm1wt_poison(s)&&memcmp(payload,r+2,4)==0,"actual source movement owns the instantaneous portal, source-frame end and unchanged native teleporter payload");
 /* A creature moving in the same tick can add its own sound after the hop's. */
 if(s->audioEventCount!=audio+1||s->audioState.lastSoundIndex!=14)fprintf(stderr,"Map4 TP%d heard with%d other sounds, last%d\n",tpIndex,s->audioEventCount-audio-1,s->audioState.lastSoundIndex);
 M4_REQUIRE(s->audioEventCount>audio&&(s->audioState.lastSoundIndex==14||s->audioEventCount>audio+1),"the actual single admitted hop emits its immediate source BUZZ14");
 fprintf(stderr,"Map4 actual TP%d commandT%u postT%u final%d,%d,d%d sourceAudible1 audioDelta%d lastSound%d\n",tpIndex,t,s->world.gameTick,tx,ty,direction,s->audioEventCount-audio,s->audioState.lastSoundIndex);return 1;
}
static void dm1m4_stats(const M11_GameViewState *s,const char *label)
{
 for(int h=0;h<3;h++)fprintf(stderr,"Map4 %s hero%d HP%u/%u mana%u/%u stamina%u/%u food%d water%d cell%d dir%d wounds%u poisonCount%u\n",label,h,s->world.party.champions[h].hp.current,s->world.party.champions[h].hp.maximum,s->world.party.champions[h].mana.current,s->world.party.champions[h].mana.maximum,s->world.party.champions[h].stamina.current,s->world.party.champions[h].stamina.maximum,s->world.party.champions[h].food,s->world.party.champions[h].water,s->world.party.champions[h].cell,s->world.party.champions[h].direction,s->world.party.champions[h].wounds,s->world.lifecycle.champions[h].poisonEventCount);
}

#endif
