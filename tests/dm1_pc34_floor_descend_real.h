/* Natural PC34 continuation to the next source down stair. Replans against
 * live groups and uses ordinary M11 input; no party pose is installed. */
#ifndef DM1_PC34_FLOOR_DESCEND_REAL_H
#define DM1_PC34_FLOOR_DESCEND_REAL_H
#include <SDL3/SDL.h>
static struct M11_Dm1CurrentMouseState dm1fd_eye_mouse;
static int dm1fd_eye_current_mouse(void *user,struct M11_Dm1CurrentMouseState *out)
{if(!user||!out)return 0;*out=*(const struct M11_Dm1CurrentMouseState *)user;return 1;}
static int dm1fd_eye_host_clock(void *user,uint64_t *out)
{if(!user||!out)return 0;*out=SDL_GetTicks();return 1;}
#define FD_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Floor descent: %s map%d:%d,%d,d%d GT%u HP%u/%u/%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 0;}}while(0)
static int dm1fd_fireball_power(M11_GameViewState *s,unsigned char *fb,int power)
{
 struct RuneSequence_Compat runes={3,{0x60+power,0x69,0x6f,0}};
 int cost=0,spellIndex=-1;
 unsigned packed=0;
 struct SpellDefinition_Compat spell;
 unsigned mana=s->world.party.champions[0].mana.current;
 FD_REQUIRE(F0753_MAGIC_ComputeManaCost_Compat(&runes,&cost)&&
  power>=1&&power<=4&&
  F0750_MAGIC_EncodeRuneSequence_Compat(&runes,&packed)&&
  packed==((unsigned)(0x60+power)<<24|0x00696f00u)&&
  F0752_MAGIC_LookupSpellInTable_Compat(packed,&spellIndex,&spell)&&
  spell.skillIndex==16&&mana>=(unsigned)cost&&!s->actionDisabledTicks[0],
  "original higher-power Ful Ir has source rune cost and a practiced real caster");
 if(!s->spellPanelOpen)
  FD_REQUIRE(dm1heal_click(s,fb,319,74),"ordinary UI opens the original rune panel");
 if(s->dm1SpellCasting.magicCasterIndex!=0)
  FD_REQUIRE(dm1heal_click(s,fb,235,43)&&
   s->dm1SpellCasting.magicCasterIndex==0,"ordinary rune UI selects CHANI");
 FD_REQUIRE(s->spellBuffer.runeCount==0&&
  dm1heal_click(s,fb,236+14*power,52)&&dm1heal_click(s,fb,278,52)&&
  dm1heal_click(s,fb,278,52)&&
  s->world.party.champions[0].mana.current==mana-(unsigned)cost&&
  s->spellBuffer.runeCount==3,
  "ordinary higher-power Ful Ir rune clicks pay the exact source cost");
 M11_GameView_Draw(s,fb,320,200);
 uint32_t castTick=s->world.gameTick;
 FD_REQUIRE(M11_GameView_HandlePointerButton(s,250,68,M11_DM1_MOUSE_MASK_LEFT)!=
  M11_GAME_INPUT_IGNORED,"ordinary CAST dispatches the paid higher-power Ful Ir");
 (void)M11_GameView_HandlePointerButtonRelease(s,250,68,M11_DM1_MOUSE_MASK_LEFT);
 int owned=0;
 for(int i=0;i<PROJECTILE_LIST_CAPACITY;i++){
  const struct ProjectileInstance_Compat *p=&s->world.projectiles.entries[i];
  if(p->reserved3&&p->projectileSubtype==PROJECTILE_SUBTYPE_FIREBALL&&
   p->ownerKind==PROJECTILE_OWNER_CHAMPION&&p->ownerIndex==0&&
   p->launchedAtTick==(int)castTick)owned++;
 }
 fprintf(stderr,"Map8 PowerFulIr power%d sourceCost%d mana%u->%u C14owned%d GT%u->%u\n",
  power,cost,mana,s->world.party.champions[0].mana.current,owned,
  castTick,s->world.gameTick);
 FD_REQUIRE(owned==1&&s->world.gameTick==castTick+1&&
  s->spellBuffer.runeCount==0&&dm1iron_party_alive(s),
  "accepted higher-power Ful Ir creates exactly one native caster-owned Fireball");
 idle(s,5);
 return 1;
}
static int dm1fd_events(const M11_GameViewState *s,int map,int x,int y,uint32_t when,int effect)
{int n=0;for(int i=0;i<dm1wt_event_rows(s);i++){struct TimelineEvent_Compat e;if(dm1wt_event_at(s,i,&e)&&e.kind==TIMELINE_EVENT_SQUARE_STATE&&e.mapIndex==map&&e.mapX==x&&e.mapY==y&&e.fireAtTick==when&&e.aux1==effect)n++;}return n;}
static int dm1fd_same_timeline_event(const struct TimelineEvent_Compat *a,const struct TimelineEvent_Compat *b)
{return a->kind==b->kind&&a->fireAtTick==b->fireAtTick&&a->mapIndex==b->mapIndex&&a->mapX==b->mapX&&a->mapY==b->mapY&&a->cell==b->cell&&a->aux0==b->aux0&&a->aux1==b->aux1&&a->aux2==b->aux2&&a->aux3==b->aux3&&a->aux4==b->aux4;}
static int dm1fd_timeline_event_is_new(const M11_GameViewState *s,const struct TimelineEvent_Compat *event,int eventIndex,const struct TimelineEvent_Compat *before,int beforeCount)
{int oldMatches=0,currentMatches=0;for(int i=0;i<beforeCount;i++)oldMatches+=dm1fd_same_timeline_event(event,&before[i]);for(int i=0;i<eventIndex;i++){struct TimelineEvent_Compat prior;if(dm1wt_event_at(s,i,&prior))currentMatches+=dm1fd_same_timeline_event(event,&prior);}return currentMatches>=oldMatches;}
/* ReDMCSB MOVESENS.C:F0276:1776-1785 resolves HOLD to SET/CLEAR before F0272 queues the square event. */
static int dm1fd_sensor_event_effect_matches(int sensorEffect,int eventEffect)
{return sensorEffect==DM1_EFFECT_HOLD?(eventEffect==DM1_EFFECT_SET||eventEffect==DM1_EFFECT_CLEAR):eventEffect==sensorEffect;}
static void dm1fd_report_frontier(M11_GameViewState *s,int mapIndex)
{
 const struct DungeonMapDesc_Compat *map=&s->world.dungeon->maps[mapIndex];
 fprintf(stderr,"Map%d frontier size%dx%d\n",mapIndex,map->width,map->height);
 for(int y=0;y<map->height;y++){
  fprintf(stderr,"Map%d grid %02d ",mapIndex,y);
  for(int x=0;x<map->width;x++){
   unsigned char tile=s->world.dungeon->tiles[mapIndex].squareData[x*map->height+y];int e=(tile>>5)&7;
   fputc(e==DUNGEON_ELEMENT_WALL?'#':e==DUNGEON_ELEMENT_DOOR?'D':e==DUNGEON_ELEMENT_STAIRS?'S':e==DUNGEON_ELEMENT_PIT?'P':e==DUNGEON_ELEMENT_TELEPORTER?'T':e==DUNGEON_ELEMENT_FAKEWALL?'F':'.',stderr);
  }
  fputc('\n',stderr);
 }
 for(int x=0;x<map->width;x++)for(int y=0;y<map->height;y++){
  unsigned char tile=s->world.dungeon->tiles[mapIndex].squareData[x*map->height+y];
  if(((tile>>5)&7)==DUNGEON_ELEMENT_FAKEWALL)fprintf(stderr,"Map%d fakewall%d,%d byte%02x imaginary%d open%d\n",mapIndex,x,y,tile,!!(tile&1),!!(tile&4));
  if(((tile>>5)&7)==DUNGEON_ELEMENT_DOOR){unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,mapIndex,x,y);int button=-1,doorIndex=-1;while(t!=THING_NONE&&t!=THING_ENDOFLIST){if(THING_GET_TYPE(t)==THING_TYPE_DOOR){doorIndex=THING_GET_INDEX(t);if(doorIndex<s->world.things->doorCount)button=s->world.things->doors[doorIndex].button;break;}t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t);}fprintf(stderr,"Map%d door%d,%d byte%02x state%d thing%d button%d\n",mapIndex,x,y,tile,tile&7,doorIndex,button);}
  if(((tile>>5)&7)==DUNGEON_ELEMENT_TELEPORTER){struct PartyState_Compat p=s->world.party;struct PostMoveResolution_Compat post;p.mapIndex=mapIndex;p.mapX=x;p.mapY=y;int ok=F0704_MOVEMENT_ResolvePostMoveEnvironment_Compat(s->world.dungeon,s->world.things,&p,s->world.gameTick,&post);fprintf(stderr,"Map%d teleporter%d,%d byte%02x resolve%d target%d:%d,%d,d%d\n",mapIndex,x,y,tile,ok,ok?post.finalMapIndex:-1,ok?post.finalMapX:-1,ok?post.finalMapY:-1,ok?post.finalDirection:-1);}
 }
 for(int x=0;x<map->width;x++)for(int y=0;y<map->height;y++){
  unsigned char tile=s->world.dungeon->tiles[mapIndex].squareData[x*map->height+y];if(((tile>>5)&7)!=DUNGEON_ELEMENT_STAIRS)continue;
  struct PartyState_Compat p=s->world.party;struct StairsTransitionResult_Compat r;p.mapIndex=mapIndex;p.mapX=x;p.mapY=y;
  int ok=F0705_MOVEMENT_ResolveStairsTransition_Compat(s->world.dungeon,&p,&r);
  fprintf(stderr,"Map%d stair%d,%d flags%02x resolve%d up%d target%d:%d,%d,d%d\n",mapIndex,x,y,tile,ok,ok?r.stairUp:-1,ok?r.toMapIndex:-1,ok?r.newMapX:-1,ok?r.newMapY:-1,ok?r.newDirection:-1);
 }
 for(int gi=0;gi<s->world.things->groupCount;gi++)if(s->world.things->groups[gi].health[0]){
  int x,y;unsigned cells;if(locate_group(s,gi,&x,&y,&cells)==mapIndex)fprintf(stderr,"Map%d group%d at%d,%d type%d hp%u\n",mapIndex,gi,x,y,s->world.things->groups[gi].creatureType,s->world.things->groups[gi].health[0]);
 }
 for(int x=0;x<map->width;x++)for(int y=0;y<map->height;y++){
  unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,mapIndex,x,y);int guard=0;
  while(thing!=THING_NONE&&thing!=THING_ENDOFLIST&&guard++<128){
   if(THING_GET_TYPE(thing)==THING_TYPE_SENSOR){int si=THING_GET_INDEX(thing);if(si<s->world.things->sensorCount){const struct DungeonSensor_Compat *sensor=&s->world.things->sensors[si];fprintf(stderr,"Map%d sensor%d at%d,%d type%d data%d effect%d value%d once%d local%d target%d,%d cell%d\n",mapIndex,si,x,y,sensor->sensorType,sensor->sensorData,sensor->effect,sensor->value,sensor->onceOnly,sensor->localEffect,sensor->targetMapX,sensor->targetMapY,sensor->targetCell);}}
   else if(THING_GET_TYPE(thing)==THING_TYPE_TEXTSTRING){int ti=THING_GET_INDEX(thing);char text[256];int n=F0508_DUNGEON_DecodeTextStringThing_Compat(s->world.things,ti,DUNGEON_TEXT_TYPE_INSCRIPTION|DUNGEON_TEXT_MASK_DECODE_EVEN_IF_INVISIBLE,text,sizeof(text));fprintf(stderr,"Map%d inscription%d at%d,%d decoded%d: %s\n",mapIndex,ti,x,y,n,n>=0?text:"<decode failed>");}
   else if(THING_GET_TYPE(thing)!=THING_TYPE_GROUP)fprintf(stderr,"Map%d thing at%d,%d id%04x type%d index%d object%d subtype%d\n",mapIndex,x,y,thing,THING_GET_TYPE(thing),THING_GET_INDEX(thing),dm1_v1_dungeon_get_object_type_pc34(s->world.things,thing),dm1_v1_dungeon_get_object_subtype_pc34(s->world.things,thing));
   thing=F0512_DUNGEON_GetThingNext_Compat(s->world.things,thing);
  }
 }
}
static int dm1fd_plan_down_stair(M11_GameViewState *s,int fromMap,int toMap,int *firstAction,int *stairX,int *stairY,int ignoreGroups)
{
 enum{SIDE=32,N=SIDE*SIDE*4};int q[N],prev[N],via[N],head=0,tail=0,goal=-1,gx=-1,gy=-1;
 static const int moves[6]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT,MOVE_TURN_RIGHT,MOVE_TURN_LEFT};
 if(fromMap<0||toMap<0||fromMap>=s->world.dungeon->header.mapCount||toMap>=s->world.dungeon->header.mapCount||s->world.party.mapIndex!=fromMap||s->world.dungeon->maps[fromMap].width>SIDE||s->world.dungeon->maps[fromMap].height>SIDE)return 0;
#define FD_NODE(x,y,d) (((((y)*SIDE)+(x))<<2)|((d)&3))
 for(int i=0;i<N;i++)prev[i]=-2;int start=FD_NODE(s->world.party.mapX,s->world.party.mapY,s->world.party.direction);prev[start]=-1;q[tail++]=start;
 while(head<tail&&goal<0){int node=q[head++],x=(node>>2)%SIDE,y=node>>7,d=node&3;struct PartyState_Compat p=s->world.party;p.mapIndex=fromMap;p.mapX=x;p.mapY=y;p.direction=d;
  struct MovementResult_Compat forward;struct PartyState_Compat on=p;struct StairsTransitionResult_Compat stairs;
  if(F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&on,MOVE_FORWARD,&forward)&&forward.newMapIndex==fromMap){unsigned char tile=s->world.dungeon->tiles[fromMap].squareData[forward.newMapX*s->world.dungeon->maps[fromMap].height+forward.newMapY];on.mapX=forward.newMapX;on.mapY=forward.newMapY;on.direction=forward.newDirection;if(((tile>>5)&7)==DUNGEON_ELEMENT_STAIRS&&(ignoreGroups||dm1m4_group(s,fromMap,forward.newMapX,forward.newMapY)<0)&&F0705_MOVEMENT_ResolveStairsTransition_Compat(s->world.dungeon,&on,&stairs)&&stairs.transitioned&&!stairs.stairUp&&stairs.fromMapIndex==fromMap&&stairs.toMapIndex==toMap&&stairs.newMapX>=0&&stairs.newMapY>=0&&stairs.newMapX<s->world.dungeon->maps[toMap].width&&stairs.newMapY<s->world.dungeon->maps[toMap].height&&(ignoreGroups||dm1m4_group(s,toMap,stairs.newMapX,stairs.newMapY)<0)){goal=node;gx=forward.newMapX;gy=forward.newMapY;break;}}
  for(int k=0;k<6;k++){
   struct MovementResult_Compat edge;struct PartyState_Compat step=p;
   if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&step,moves[k],&edge)||edge.newMapIndex!=fromMap)continue;
   int nx=edge.newMapX,ny=edge.newMapY,nd=edge.newDirection;
   if(k<4){
    if(nx<0||ny<0||nx>=s->world.dungeon->maps[fromMap].width||ny>=s->world.dungeon->maps[fromMap].height)continue;
    unsigned char tile=s->world.dungeon->tiles[fromMap].squareData[nx*s->world.dungeon->maps[fromMap].height+ny];int element=(tile>>5)&7;
    if(!ignoreGroups&&dm1m4_group(s,fromMap,nx,ny)>=0)continue;
    step.mapX=nx;step.mapY=ny;step.direction=nd;struct PostMoveResolution_Compat post;
    if(!F0704_MOVEMENT_ResolvePostMoveEnvironment_Compat(s->world.dungeon,s->world.things,&step,s->world.gameTick,&post))continue;
    if(element==DUNGEON_ELEMENT_STAIRS||(element==DUNGEON_ELEMENT_PIT&&(tile&8)&&!(tile&1))||post.finalMapIndex!=fromMap||(!ignoreGroups&&dm1m4_group(s,fromMap,post.finalMapX,post.finalMapY)>=0))continue;
    nx=post.finalMapX;ny=post.finalMapY;nd=post.finalDirection;
   }
   int next=FD_NODE(nx,ny,nd);if(prev[next]==-2){prev[next]=node;via[next]=k;q[tail++]=next;}
  }
  if(goal>=0)break;
 }
 if(goal<0){if(fromMap>=7&&!ignoreGroups)dm1fd_report_frontier(s,fromMap);return 0;}int count=0,route[N];while(prev[goal]>=0){route[count++]=via[goal];goal=prev[goal];}*firstAction=count?route[count-1]:-1;*stairX=gx;*stairY=gy;return 1;
#undef FD_NODE
}
static int dm1fd_plan_square(M11_GameViewState *s,int map,int goalX,int goalY,int *firstAction,int ignoreGroups)
{
 enum{SIDE=32,N=SIDE*SIDE*4};int q[N],prev[N],via[N],head=0,tail=0,goal=-1;
 static const int moves[6]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT,MOVE_TURN_RIGHT,MOVE_TURN_LEFT};
 if(map<0||map>=s->world.dungeon->header.mapCount||s->world.party.mapIndex!=map||s->world.dungeon->maps[map].width>SIDE||s->world.dungeon->maps[map].height>SIDE||goalX<0||goalY<0||goalX>=s->world.dungeon->maps[map].width||goalY>=s->world.dungeon->maps[map].height)return 0;
#define FDS_NODE(x,y,d) (((((y)*SIDE)+(x))<<2)|((d)&3))
 for(int i=0;i<N;i++)prev[i]=-2;int start=FDS_NODE(s->world.party.mapX,s->world.party.mapY,s->world.party.direction);prev[start]=-1;q[tail++]=start;
 while(head<tail&&goal<0){int node=q[head++],x=(node>>2)%SIDE,y=node>>7,d=node&3;struct PartyState_Compat p=s->world.party;p.mapIndex=map;p.mapX=x;p.mapY=y;p.direction=d;if(x==goalX&&y==goalY){goal=node;break;}
  for(int k=0;k<6;k++){struct MovementResult_Compat edge;struct PartyState_Compat step=p;if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&step,moves[k],&edge)||edge.newMapIndex!=map)continue;int nx=edge.newMapX,ny=edge.newMapY,nd=edge.newDirection;if(k<4){if(nx<0||ny<0||nx>=s->world.dungeon->maps[map].width||ny>=s->world.dungeon->maps[map].height)continue;unsigned char tile=s->world.dungeon->tiles[map].squareData[nx*s->world.dungeon->maps[map].height+ny];int element=(tile>>5)&7;if(element==DUNGEON_ELEMENT_STAIRS||(element==DUNGEON_ELEMENT_PIT&&(tile&8)&&!(tile&1))||(!ignoreGroups&&dm1m4_group(s,map,nx,ny)>=0))continue;step.mapX=nx;step.mapY=ny;step.direction=nd;struct PostMoveResolution_Compat post;if(!F0704_MOVEMENT_ResolvePostMoveEnvironment_Compat(s->world.dungeon,s->world.things,&step,s->world.gameTick,&post)||post.finalMapIndex!=map||(!ignoreGroups&&dm1m4_group(s,map,post.finalMapX,post.finalMapY)>=0))continue;nx=post.finalMapX;ny=post.finalMapY;nd=post.finalDirection;}int next=FDS_NODE(nx,ny,nd);if(prev[next]==-2){prev[next]=node;via[next]=k;q[tail++]=next;}}
 }
 if(goal<0)return 0;int count=0,route[N];while(prev[goal]>=0){route[count++]=via[goal];goal=prev[goal];}if(firstAction)*firstAction=count?route[count-1]:-1;return 1;
#undef FDS_NODE
}
static int dm1fd_evade_steps=256; /* Then the caller looks round again. */
static int dm1fd_evade(M11_GameViewState *s,int map,int x,int y,int preference)
{
 static const int moves[6]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT,MOVE_TURN_RIGHT,MOVE_TURN_LEFT};
 static const M12_MenuInput inputs[6]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_TURN_RIGHT,M12_MENU_INPUT_TURN_LEFT};
 unsigned short visits[32][32]={{0}};
 for(int n=0;n<dm1fd_evade_steps&&dm1iron_party_alive(s);n++){
  int px=s->world.party.mapX,py=s->world.party.mapY,action=-1;
  if(s->world.party.mapIndex!=map)return 0;
  if(px==x&&py==y)return 1;
  if(!dm1cavern_wait_step_gate(s)||!dm1wt_poison(s))return 0;
  visits[px][py]++;
  if(!dm1fd_plan_square(s,map,x,y,&action,0)||action<0){
   int best=-100000;action=-1;
   for(int a=0;a<4;a++){
    struct MovementResult_Compat edge;struct PartyState_Compat predicted=s->world.party;
    if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&predicted,moves[a],&edge)||edge.newMapIndex!=map)continue;
    int nx=edge.newMapX,ny=edge.newMapY;
    if(nx<0||ny<0||nx>=32||ny>=32||dm1m4_group(s,map,nx,ny)>=0)continue;
    unsigned char tile=s->world.dungeon->tiles[map].squareData[nx*s->world.dungeon->maps[map].height+ny];
    if(((tile>>5)&7)==DUNGEON_ELEMENT_STAIRS||((tile>>5)&7)==DUNGEON_ELEMENT_PIT)continue;
    predicted.mapX=nx;predicted.mapY=ny;predicted.direction=edge.newDirection;
    struct PostMoveResolution_Compat post;
    if(!F0704_MOVEMENT_ResolvePostMoveEnvironment_Compat(s->world.dungeon,s->world.things,&predicted,s->world.gameTick,&post)||post.finalMapIndex!=map||post.finalMapX!=nx||post.finalMapY!=ny)continue;
    int near=30;
    for(int gi=0;gi<s->world.things->groupCount;gi++){
     int gx,gy;if(locate_group(s,gi,&gx,&gy,NULL)!=map)continue;
     int d=abs(nx-gx)+abs(ny-gy);if(d<near)near=d;
    }
    int score=(near<6?near:6)*preference-abs(nx-x)-abs(ny-y)-visits[nx][ny]*4;
    if(score>best){best=score;action=a;}
   }
   if(action<0){
    if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED) return 0;
    continue;
   }
  }
  if(M11_GameView_HandleInput(s,inputs[action])==M11_GAME_INPUT_IGNORED)return 0;
 }
 return 0;
}
static int dm1fd_assisted_walk(void)
{
 return getenv("FIRESTAFF_TEST_DM1_EARLY_COMBAT_ASSIST")!=NULL&&dm1fd_test_resource_assists_enabled();
}
/* A creature stands on the way. The assisted party turns to it and strikes
 * with the front fighter's real action menu, as often as it takes, or waits
 * when the creature has moved off or cannot be hurt by a weapon. One decision
 * per call; the caller plans again against the live level. */
static int dm1fd_push_through(M11_GameViewState *s,int map,int x,int y)
{
 static const int moves[6]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT,MOVE_TURN_RIGHT,MOVE_TURN_LEFT};
 static const M12_MenuInput inputs[6]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_TURN_RIGHT,M12_MENU_INPUT_TURN_LEFT};
 int action=-1;struct MovementResult_Compat edge;struct PartyState_Compat p=s->world.party;
 if(!dm1wt_poison(s)||!dm1fd_plan_square(s,map,x,y,&action,1))return 0;
 if(action<0)return 1;
 if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&p,moves[action],&edge)||edge.newMapIndex!=map)return 0;
 int gi=action<4?dm1m4_group(s,map,edge.newMapX,edge.newMapY):-1;
 if(gi<0) {
  if(M11_GameView_HandleInput(s,inputs[action])==M11_GAME_INPUT_IGNORED)(void)M11_GameView_AdvanceIdleTick(s);
  return dm1cavern_wait_step_gate(s);
 }
 static int said;if(said!=gi+1){said=gi+1;fprintf(stderr,"PUSH way map%d %d,%d->%d,%d blocked by group%d type%d HP%u tick%u\n",map,s->world.party.mapX,s->world.party.mapY,edge.newMapX,edge.newMapY,gi,s->world.things->groups[gi].creatureType,s->world.things->groups[gi].health[0],s->world.gameTick);}
 int d=edge.newMapX>s->world.party.mapX?1:edge.newMapX<s->world.party.mapX?3:edge.newMapY>s->world.party.mapY?2:0;
 struct DM1CreatureInfo_Compat info;
 int solid=F0890d_ORCH_GetCreatureInfoForWorld_Compat(&s->world,s->world.things->groups[gi].creatureType,&info)&&!(info.attributes&CREATURE_ATTR_MASK_NON_MATERIAL);
 if(!dm1cavern_face(s,d))return 0;
 if(solid&&!s->actionDisabledTicks[1]&&dm1m4_group(s,map,edge.newMapX,edge.newMapY)==gi&&dm1gem_formation(s,frame)&&dm1iron_actor_can_reach(s)) {
  int ax,ay,aw,ah;unsigned char actions[3];unsigned hp=s->world.things->groups[gi].health[0];
  if(M11_GameView_GetV1ActionIconCellZone(1,&ax,&ay,&aw,&ah)&&dm1heal_click(s,frame,ax+aw/2,ay+ah/2)&&
     M11_GameView_GetActingChampionOrdinal(s)==2&&M11_GameView_GetActingActionIndices(s,actions)) {
   int row=-1,best=-1;
   for(int a=0;a<3&&actions[a]!=0xff;a++)if(dm1_v1_action_is_melee_contact_f0407_pc34(actions[a])) {
    int damage=dm1_v1_graphic560_action_damage_factor_get_pc34(actions[a]);if(damage>best){best=damage;row=a;}
   }
   if(row>=0&&M11_GameView_GetV1ActionMenuRowZone(row,&ax,&ay,&aw,&ah)) {
    (void)dm1heal_click(s,frame,ax+aw/2,ay+ah/2);
    if(hp!=s->world.things->groups[gi].health[0])
     fprintf(stderr,"PUSH map%d group%d type%d HP%u->%u at%d,%d tick%u\n",map,gi,s->world.things->groups[gi].creatureType,hp,s->world.things->groups[gi].health[0],edge.newMapX,edge.newMapY,s->world.gameTick);
   }
  }
 }
 if(!solid&&dm1m4_group(s,map,edge.newMapX,edge.newMapY)==gi) {
  /* Only Des Ew harms a ghost. */
  if(!dm1fd_apply_mana_assist_for_test(s,"ghost-in-the-way"))return 0;
  int caster=s->world.party.champions[0].mana.current>=12&&!s->actionDisabledTicks[0]?0:s->world.party.champions[2].mana.current>=12&&!s->actionDisabledTicks[2]?2:-1;
  if(caster>=0&&!dm1des_ew_cast_for_caster(s,frame,caster))return 0;
 }
 uint32_t tick=s->world.gameTick;
 (void)M11_GameView_AdvanceIdleTick(s);
 if(s->world.gameTick==tick)(void)M11_GameView_AdvanceIdleTick(s);
 return s->world.gameTick>tick&&!s->world.pc34NativeTimelineFault&&dm1cavern_wait_step_gate(s)&&dm1wt_poison(s);
}
static int dm1fd_walk_to_square(M11_GameViewState *s,int map,int x,int y)
{
 int pushes=0;
 static const int moves[6]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT,MOVE_TURN_RIGHT,MOVE_TURN_LEFT};
 static const M12_MenuInput inputs[6]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_TURN_RIGHT,M12_MENU_INPUT_TURN_LEFT};
 const int traceGArea=map==7&&getenv("FIRESTAFF_TEST_DM1_LEVEL9_G_CHAMBER_ENTRY_ONLY")!=NULL;
 for(int n=0;n<512+pushes&&(s->world.party.mapIndex!=map||s->world.party.mapX!=x||s->world.party.mapY!=y);n++){
  if(!dm1cavern_wait_step_gate(s)||!dm1wt_poison(s))return 0;int action=-1;if(!dm1fd_plan_square(s,map,x,y,&action,0)){if(!dm1fd_assisted_walk()||++pushes>4000||!dm1fd_push_through(s,map,x,y))return 0;continue;}if(action<0)break;
  int fromX=s->world.party.mapX,fromY=s->world.party.mapY,fromDirection=s->world.party.direction;struct MovementResult_Compat edge;struct PartyState_Compat p=s->world.party;if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&p,moves[action],&edge)||edge.newMapIndex!=map)return 0;int nx=edge.newMapX,ny=edge.newMapY,nd=edge.newDirection;
  if(action<4){p.mapX=nx;p.mapY=ny;p.direction=nd;struct PostMoveResolution_Compat post;if(!F0704_MOVEMENT_ResolvePostMoveEnvironment_Compat(s->world.dungeon,s->world.things,&p,s->world.gameTick,&post)||post.finalMapIndex!=map)return 0;nx=post.finalMapX;ny=post.finalMapY;nd=post.finalDirection;}
  unsigned char beforeTiles[32*32];struct TimelineEvent_Compat beforeEvents[TIMELINE_QUEUE_CAPACITY];int beforeEventCount=0;uint32_t beforeTick=s->world.gameTick;
  if(traceGArea){size_t bytes=(size_t)s->world.dungeon->maps[map].width*s->world.dungeon->maps[map].height;if(bytes>sizeof(beforeTiles))return 0;memcpy(beforeTiles,s->world.dungeon->tiles[map].squareData,bytes);for(int q=0;q<dm1wt_event_rows(s);q++){struct TimelineEvent_Compat event;if(!dm1wt_event_at(s,q,&event))continue;if(beforeEventCount>=TIMELINE_QUEUE_CAPACITY)return 0;beforeEvents[beforeEventCount++]=event;}}
  uint32_t tick=s->world.gameTick;if(M11_GameView_HandleInput(s,inputs[action])==M11_GAME_INPUT_IGNORED||s->world.gameTick!=tick+1||!pose(s,map,nx,ny,nd)||!dm1wt_poison(s)){
   /* A creature took the square in the same tick: plan again. */
   if(dm1fd_assisted_walk()&&s->world.party.mapIndex==map&&++pushes<=4000&&!s->world.pc34NativeTimelineFault&&dm1wt_poison(s)){(void)M11_GameView_AdvanceIdleTick(s);continue;}
   return 0;}
  if(traceGArea){
   const struct DungeonMapDesc_Compat *mapDesc=&s->world.dungeon->maps[map];
   fprintf(stderr,"Map7 G edge%d from%d,%d,d%d to%d,%d,d%d tick%u->%u input%d\n",n,fromX,fromY,fromDirection,nx,ny,nd,beforeTick,s->world.gameTick,action);
   unsigned short enteredThing=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,map,nx,ny);int enteredGuard=0;
   while(enteredThing!=THING_NONE&&enteredThing!=THING_ENDOFLIST&&enteredGuard++<128){
    if(THING_GET_TYPE(enteredThing)==THING_TYPE_SENSOR){int si=THING_GET_INDEX(enteredThing);if(si<s->world.things->sensorCount){const struct DungeonSensor_Compat *enteredSensor=&s->world.things->sensors[si];if(enteredSensor->sensorType==3)fprintf(stderr,"Map7 G edge%d entered C001 sensor%d cell%d delay%d effect%d once%d target%d,%d\n",n,si,THING_GET_CELL(enteredThing),enteredSensor->value,enteredSensor->effect,enteredSensor->onceOnly,enteredSensor->targetMapX,enteredSensor->targetMapY);}}
    enteredThing=F0512_DUNGEON_GetThingNext_Compat(s->world.things,enteredThing);
   }
   for(int q=0;q<dm1wt_event_rows(s);q++){struct TimelineEvent_Compat event;if(dm1wt_event_at(s,q,&event)&&event.kind==TIMELINE_EVENT_SQUARE_STATE&&event.mapIndex==map&&dm1fd_timeline_event_is_new(s,&event,q,beforeEvents,beforeEventCount))fprintf(stderr,"Map7 G edge%d new square event due%u target%d,%d effect%d cell%d aux=%d/%d/%d/%d\n",n,event.fireAtTick,event.mapX,event.mapY,event.aux1,event.cell,event.aux0,event.aux2,event.aux3,event.aux4);}
   for(int tx=0;tx<mapDesc->width;tx++)for(int ty=0;ty<mapDesc->height;ty++){size_t offset=(size_t)tx*mapDesc->height+(size_t)ty;unsigned char old=beforeTiles[offset],now=s->world.dungeon->tiles[map].squareData[offset];if(old!=now)fprintf(stderr,"Map7 G edge%d tile%d,%d %02x->%02x\n",n,tx,ty,old,now);}
   int aAction=-1,aReachable=dm1fd_plan_square(s,map,14,20,&aAction,0);fprintf(stderr,"Map7 G edge%d A-plate live reachability%d action%d party%d,%d,d%d\n",n,aReachable,aAction,s->world.party.mapX,s->world.party.mapY,s->world.party.direction);
  }
 }
 return s->world.party.mapIndex==map&&s->world.party.mapX==x&&s->world.party.mapY==y;
}
/* ReDMCSB MENU.C:44-49,65 and SYMBOL.C:F0399:17-39 define
 * the paid power and Ya symbols for the original stamina potion. */
static int dm1fd_prepare_ya(M11_GameViewState *s,unsigned char *fb,int power)
{
 int slot=-1;
 unsigned short flask=THING_NONE;
 for(int i=0;i<CHAMPION_SLOT_COUNT;i++){
  unsigned short t=s->world.party.champions[2].inventory[i];
  if(t!=THING_NONE&&(t&0x3fff)==0x2015){slot=i;flask=t;break;}
 }
 unsigned mana=s->world.party.champions[2].mana.current;
 int skill=M11_GameView_GetSkillLevel(s,2,13);
 fprintf(stderr,"Map8 native Ya resources caster2 mana%u skill%d flaskSlot%d type%d flask%04x owners%d cursor%04x T%u\n",
  mana,skill,slot,s->world.things->potions[21].type,flask,slot>=0?dm1cavern_owners(s,flask):-1,
  DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s),s->world.gameTick);
 FD_REQUIRE(slot>=0&&s->world.things->potions[21].type==20&&power>=1&&power<=2&&mana>=(power==1?3u:5u)&&skill>=2&&
  dm1cavern_owners(s,flask)==1&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,
  "original empty flask, actual Healing skill and finite mana admit Lo Ya");
 unsigned short hand=s->world.party.champions[2].inventory[CHAMPION_SLOT_ACTION_HAND];
 if(slot!=CHAMPION_SLOT_ACTION_HAND){
  FD_REQUIRE(dm1heal_open_inventory(s,fb,2)&&dm1heal_click_slot(s,fb,slot)&&
   DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==flask&&dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND)&&
   DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==hand,"actual inventory equips WUUF's original empty flask");
  if(hand!=THING_NONE)FD_REQUIRE(dm1heal_click_slot(s,fb,slot)&&
   DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,"original action-hand object uses the vacated flask slot");
 }
 FD_REQUIRE(dm1heal_close_inventory(s,fb,2)&&s->world.party.champions[2].inventory[CHAMPION_SLOT_ACTION_HAND]==flask,
  "the real caster action hand owns the original flask");
 if(!s->spellPanelOpen)FD_REQUIRE(dm1heal_click(s,fb,319,74),"open original rune panel");
 if(s->dm1SpellCasting.magicCasterIndex!=2)FD_REQUIRE(dm1heal_click(s,fb,295,43)&&
  s->dm1SpellCasting.magicCasterIndex==2,"actual caster tab selects WUUF");
 FD_REQUIRE(s->spellBuffer.runeCount==0&&dm1heal_click(s,fb,236+(power-1)*14,52)&&
  s->world.party.champions[2].mana.current==mana-(unsigned)power&&dm1heal_click(s,fb,236,52)&&
  s->world.party.champions[2].mana.current==mana-(power==1?3u:5u)&&dm1heal_click(s,fb,250,68)&&
  s->spellBuffer.runeCount==0&&s->world.things->potions[21].type==11&&
  s->world.things->potions[21].power>=power*40&&s->world.things->potions[21].power<=power*40+15,
  "real Lo Ya pays exact rune costs and creates a source-bounded native stamina potion");
 if(slot!=CHAMPION_SLOT_ACTION_HAND){
  FD_REQUIRE(dm1heal_open_inventory(s,fb,2)&&dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND)&&
   DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==flask&&dm1heal_click_slot(s,fb,slot)&&
   DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==hand,"prepared original flask returns to its carried slot");
  if(hand!=THING_NONE)FD_REQUIRE(dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND)&&
   DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,"restore WUUF's original action-hand object");
 }
 FD_REQUIRE(dm1heal_close_inventory(s,fb,2)&&dm1wt_poison(s)&&dm1cavern_owners(s,flask)==1&&
  s->world.party.champions[2].inventory[slot]==flask&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,
  "paid casting time preserves living original champions, native poison and unique flask ownership");
 fprintf(stderr,"actual %s caster2 mana%u->%u power%u T%u\n","Lo Ya",mana,s->world.party.champions[2].mana.current,s->world.things->potions[21].power,s->world.gameTick);
 return 1;
}

static int dm1fd_drink_ya(M11_GameViewState *s,unsigned char *fb,int recipient)
{
 int slot=-1;unsigned short flask=THING_NONE;
 for(int i=0;i<CHAMPION_SLOT_COUNT;i++){
  unsigned short t=s->world.party.champions[2].inventory[i];
  if(t!=THING_NONE&&THING_GET_TYPE(t)==THING_TYPE_POTION&&s->world.things->potions[THING_GET_INDEX(t)].type==11){slot=i;flask=t;break;}
 }
 if(slot<0)return 0;
 unsigned before=s->world.party.champions[recipient].stamina.current;
 if(!dm1heal_open_inventory(s,fb,2)||!dm1heal_click_slot(s,fb,slot)||
  DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=flask||!dm1heal_open_inventory(s,fb,recipient)||
  !dm1heal_click(s,fb,64,54)||s->world.things->potions[THING_GET_INDEX(flask)].type!=20||
  s->world.party.champions[recipient].stamina.current<=before||
  !dm1heal_open_inventory(s,fb,2)||!dm1heal_click_slot(s,fb,slot)||!dm1heal_close_inventory(s,fb,2))return 0;
 fprintf(stderr,"Map8 native Ya recipient%d stamina%u->%u T%u\n",recipient,before,s->world.party.champions[recipient].stamina.current,s->world.gameTick);
 return 1;
}
/* Recover native mana at the opened Door132 before spending another
 * original flask dose. Rest can wake normally when a creature approaches. */
static int dm1fd_map8_recover_ya(M11_GameViewState *s,unsigned char *fb)
{
 unsigned start=s->world.gameTick;
 if(s->world.party.champions[2].mana.current<3){
  if(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)==M11_GAME_INPUT_IGNORED||!s->resting)return 0;
  for(int n=0;n<256&&s->resting&&s->world.party.champions[2].mana.current<3;n++){
   if(dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY)<3)break;
   if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||!dm1iron_party_alive(s))return 0;
  }
  if(s->resting)(void)M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE);
 }
 fprintf(stderr,"Map8 native rest for Ya T%u->%u mana%u stamina%u nearest%d\n",
  start,s->world.gameTick,s->world.party.champions[2].mana.current,
  s->world.party.champions[2].stamina.current,dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY));
 return s->world.party.champions[2].mana.current>=3&&dm1fd_prepare_ya(s,fb,1)&&dm1fd_drink_ya(s,fb,2);
}
/* Follow the source terrain route through the southern passage. Stop if a
 * live group blocks a step; the caller must not install a pose or clear it. */
static int dm1fd_map8_door122_route(M11_GameViewState *s,unsigned char *fb)
{
 static const int moves[6]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT,MOVE_TURN_RIGHT,MOVE_TURN_LEFT};
 static const M12_MenuInput inputs[6]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_TURN_RIGHT,M12_MENU_INPUT_TURN_LEFT};
 for(int step=0;step<600;step++){
  if(s->world.party.mapIndex!=8||!dm1iron_party_alive(s)||!dm1wt_poison(s))return 0;
  if(s->world.party.mapX==3&&s->world.party.mapY==23)return 1;
  if(!dm1cavern_wait_step_gate(s))return 0;
  int action=-1;
  if(!dm1fd_plan_square(s,8,3,23,&action,1)||action<0)return 0;
  struct PartyState_Compat p=s->world.party;struct MovementResult_Compat edge;
  if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&p,moves[action],&edge)||edge.newMapIndex!=8)return 0;
  int group=action<4?dm1m4_group(s,8,edge.newMapX,edge.newMapY):-1;
  if(group>=0){
   fprintf(stderr,"Map8 Door122 blocked by native group%d at%d,%d GT%u\n",
    group,edge.newMapX,edge.newMapY,s->world.gameTick);
   return 0;
  }
  int nx=edge.newMapX,ny=edge.newMapY,nd=edge.newDirection;
  if(action<4){
   p.mapX=nx;p.mapY=ny;p.direction=nd;struct PostMoveResolution_Compat post;
   if(!F0704_MOVEMENT_ResolvePostMoveEnvironment_Compat(s->world.dungeon,s->world.things,&p,s->world.gameTick,&post)||post.finalMapIndex!=8)return 0;
   nx=post.finalMapX;ny=post.finalMapY;nd=post.finalDirection;
  }
  uint32_t tick=s->world.gameTick;
  if(M11_GameView_HandleInput(s,inputs[action])==M11_GAME_INPUT_IGNORED||s->world.gameTick!=tick+1||!pose(s,8,nx,ny,nd))return 0;
  fprintf(stderr,"Map8 Door122 native step%d party%d,%d GT%u HP%u/%u/%u stamina%u/%u/%u\n",step,nx,ny,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.party.champions[0].stamina.current,s->world.party.champions[1].stamina.current,s->world.party.champions[2].stamina.current);
 }
 return 0;
}
static int dm1fd_approach_group_one(M11_GameViewState *s,int map,int gx,int gy)
{
 enum{SIDE=32,N=SIDE*SIDE*4};int q[N],prev[N],via[N],head=0,tail=0,goal=-1;
 static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
 static const int moves[6]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT,MOVE_TURN_RIGHT,MOVE_TURN_LEFT};
 static const M12_MenuInput inputs[6]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_TURN_RIGHT,M12_MENU_INPUT_TURN_LEFT};
 if(map<0||map>=s->world.dungeon->header.mapCount||s->world.party.mapIndex!=map||s->world.dungeon->maps[map].width>SIDE||s->world.dungeon->maps[map].height>SIDE)return 0;
 int aimOffset=(s->world.party.champions[1].direction+4-s->world.party.direction)&3;
#define FDA_NODE(x,y,d) (((((y)*SIDE)+(x))<<2)|((d)&3))
 for(int i=0;i<N;i++)prev[i]=-2;int start=FDA_NODE(s->world.party.mapX,s->world.party.mapY,s->world.party.direction);prev[start]=-1;q[tail++]=start;
 while(head<tail&&goal<0){int node=q[head++],x=(node>>2)%SIDE,y=node>>7,d=node&3,aim=(d+aimOffset)&3;if(x+dx[aim]==gx&&y+dy[aim]==gy){goal=node;break;}struct PartyState_Compat p=s->world.party;p.mapIndex=map;p.mapX=x;p.mapY=y;p.direction=d;
  for(int k=0;k<6;k++){struct MovementResult_Compat edge;struct PartyState_Compat step=p;if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&step,moves[k],&edge)||edge.newMapIndex!=map||edge.newMapX<0||edge.newMapY<0||edge.newMapX>=s->world.dungeon->maps[map].width||edge.newMapY>=s->world.dungeon->maps[map].height)continue;int nx=edge.newMapX,ny=edge.newMapY,nd=edge.newDirection;if(k<4){unsigned char tile=s->world.dungeon->tiles[map].squareData[nx*s->world.dungeon->maps[map].height+ny];int element=(tile>>5)&7;if(element==DUNGEON_ELEMENT_STAIRS||(element==DUNGEON_ELEMENT_PIT&&(tile&8)&&!(tile&1))||dm1m4_group(s,map,nx,ny)>=0)continue;step.mapX=nx;step.mapY=ny;step.direction=nd;struct PostMoveResolution_Compat post;if(!F0704_MOVEMENT_ResolvePostMoveEnvironment_Compat(s->world.dungeon,s->world.things,&step,s->world.gameTick,&post)||post.finalMapIndex!=map||dm1m4_group(s,map,post.finalMapX,post.finalMapY)>=0)continue;nx=post.finalMapX;ny=post.finalMapY;nd=post.finalDirection;}int next=FDA_NODE(nx,ny,nd);if(prev[next]==-2){prev[next]=node;via[next]=k;q[tail++]=next;}}
 }
 if(goal<0)return 0;if(goal==start)return 1;int route[N],count=0;while(prev[goal]>=0){route[count++]=via[goal];goal=prev[goal];}int action=route[count-1];uint32_t tick=s->world.gameTick;if(M11_GameView_HandleInput(s,inputs[action])==M11_GAME_INPUT_IGNORED||s->world.gameTick!=tick+1)return 0;for(int i=0;i<5;i++)if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)return 0;return dm1wt_poison(s);
#undef FDA_NODE
}
static int dm1fd_clear_map7_mummies(M11_GameViewState *s,unsigned char *fb)
{
 struct DungeonGroup_Compat *g=&s->world.things->groups[18];static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
 int attacks=0;for(int turn=0;turn<800&&attacks<40&&(g->health[0]||g->health[1]||g->health[2]||g->health[3]);turn++){
  int gx=-1,gy=-1;unsigned cells=0;if(!dm1iron_party_alive(s)){fprintf(stderr,"Map7 probe party died turn%d pose%d:%d,%d,d%d hp%u/%u/%u\n",turn,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 0;}int groupMap=locate_group(s,18,&gx,&gy,&cells);if(groupMap!=7){fprintf(stderr,"Map7 Mummy group moved/off map turn%d groupMap%d pos%d,%d HP%u,%u,%u,%u\n",turn,groupMap,gx,gy,g->health[0],g->health[1],g->health[2],g->health[3]);return 0;}
  if(!dm1gem_formation(s,fb)||!dm1iron_party_alive(s)){fprintf(stderr,"Map7 probe formation/death turn%d pose%d,%d,d%d hp%u/%u/%u\n",turn,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 0;}
  if(s->actionDisabledTicks[1]){if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED){fprintf(stderr,"Map7 probe cooldown wait ignored\n");return 0;}continue;}
  gx=-1;gy=-1;if(locate_group(s,18,&gx,&gy,&cells)!=7){fprintf(stderr,"Map7 probe Mummy missing\n");return 0;}int d=s->world.party.champions[1].direction&3;int aim=s->world.party.mapX+dx[d]==gx&&s->world.party.mapY+dy[d]==gy&&dm1iron_actor_can_reach(s);
  if(!aim){if(!dm1fd_approach_group_one(s,7,gx,gy)){fprintf(stderr,"Map7 probe approach failed turn%d party%d,%d,d%d IAIDO d%u cell%u Mummy%d,%d\n",turn,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.party.champions[1].direction,s->world.party.champions[1].cell,gx,gy);dm1fd_report_frontier(s,7);return 0;}continue;}if(s->actionDisabledTicks[1]){if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED){fprintf(stderr,"Map7 probe idle ignored\n");return 0;}continue;}
  int x,y,w,h;unsigned char actions[3];uint64_t cursor=s->world.dm1RuntimeEventSequence;uint32_t attackTick=s->world.gameTick;
  if(!M11_GameView_GetV1ActionIconCellZone(1,&x,&y,&w,&h)||!dm1heal_click(s,fb,x+w/2,y+h/2)||M11_GameView_GetActingChampionOrdinal(s)!=2||!M11_GameView_GetActingActionIndices(s,actions)){fprintf(stderr,"Map7 probe UI attack menu failed turn%d\n",turn);return 0;}
  int row=-1,bestDamage=-1,bestStamina=INT_MAX,bestHit=-1;for(int a=0;a<3&&actions[a]!=0xff;a++){int damage=dm1_v1_graphic560_action_damage_factor_get_pc34(actions[a]),hit=dm1_v1_graphic560_action_hit_probability_get_pc34(actions[a]),stamina=dm1_v1_graphic560_action_stamina_get_pc34(actions[a]);if(!dm1_v1_action_is_melee_contact_f0407_pc34(actions[a])||damage<=0||stamina<0)continue;if(row<0||damage*hit>bestDamage*bestHit||(damage*hit==bestDamage*bestHit&&stamina<bestStamina)){row=a;bestDamage=damage;bestHit=hit;bestStamina=stamina;}}
  if(row<0||!M11_GameView_GetV1ActionMenuRowZone(row,&x,&y,&w,&h)||!dm1heal_click(s,fb,x+w/2,y+h/2)||!s->actionDisabledTicks[1]){fprintf(stderr,"Map7 probe UI attack action failed turn%d party%d,%d,d%d IAIDO d%u action%u/%u/%u\n",turn,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.party.champions[1].direction,actions[0],actions[1],actions[2]);return 0;}
  DM1RuntimeEventReceipt_Compat receipts[DM1_RUNTIME_EVENT_RECEIPT_CAPACITY];uint64_t since=cursor,dropped=0;size_t n=DM1_RuntimeEventReceiptsSince_Compat(&s->world,&since,receipts,DM1_RUNTIME_EVENT_RECEIPT_CAPACITY,&dropped);int matched=0;
  for(size_t i=0;i<n;i++)if(receipts[i].sequence>cursor&&receipts[i].kind==DM1_RUNTIME_EVENT_PLAYER_ATTACK){int miss=receipts[i].outcome==COMBAT_OUTCOME_MISS&&receipts[i].damage==0&&receipts[i].hpAfter==receipts[i].hpBefore;if(receipts[i].groupIndex!=18||receipts[i].championIndex!=1||receipts[i].mapIndex!=7||(!miss&&(receipts[i].damage<=0||receipts[i].hpAfter>=receipts[i].hpBefore))){fprintf(stderr,"Map7 invalid Mummy attack receipt tick%u group%d actor%d map%d damage%d HP%d->%d outcome%d\n",receipts[i].gameTick,receipts[i].groupIndex,receipts[i].championIndex,receipts[i].mapIndex,receipts[i].damage,receipts[i].hpBefore,receipts[i].hpAfter,receipts[i].outcome);return 0;}fprintf(stderr,"Map7 Katana receipt tick%u group%d actor%d damage%d HP%d->%d outcome%d\n",receipts[i].gameTick,receipts[i].groupIndex,receipts[i].championIndex,receipts[i].damage,receipts[i].hpBefore,receipts[i].hpAfter,receipts[i].outcome);matched++;}
  fprintf(stderr,"Map7 attack%d end tick%u->%u pose%d,%d,d%d IAIDO d%u cell%u Mummy%d,%d cells%02x dirs%02x health%u,%u,%u,%u partyHP%u/%u/%u receipts%d dropped%llu\n",attacks+1,attackTick,s->world.gameTick,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.party.champions[1].direction,s->world.party.champions[1].cell,gx,gy,cells,g->direction,g->health[0],g->health[1],g->health[2],g->health[3],s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,matched,(unsigned long long)dropped);if(!matched)return 0;attacks++;
 }
 fprintf(stderr,"Map7 probe finished attacks%d party%d,%d,d%d hp%u/%u/%u Mummy health%u,%u,%u,%u next%04x\n",attacks,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,g->health[0],g->health[1],g->health[2],g->health[3],g->next);return attacks>0&&!(g->health[0]||g->health[1]||g->health[2]||g->health[3])&&g->next==THING_NONE&&dm1iron_party_alive(s);
}
static int dm1_pc34_floor_descend_real(M11_GameViewState *s,int fromMap);
/* Test-only probe for the Level 9 G stairs and the Level 8 wall sensor at Z.
 * It cheats approach poses/resources/orientation; stair handoffs and the
 * rendered wall input use normal M11 paths. The current click result is
 * diagnostic only because source packed-cell routing remains unresolved. */
static int dm1fd_probe_level9_g_to_level8_z(M11_GameViewState *s,unsigned char *fb)
{
 const int map8=8,map7=7;unsigned char before8[1024],before7[1024];
 if(!s||!s->world.dungeon||s->world.party.mapIndex!=map8||
    s->world.dungeon->maps[map8].width*s->world.dungeon->maps[map8].height>1024||
    s->world.dungeon->maps[map7].width*s->world.dungeon->maps[map7].height>1024)return 0;
 memcpy(before8,s->world.dungeon->tiles[map8].squareData,
        (size_t)s->world.dungeon->maps[map8].width*s->world.dungeon->maps[map8].height);
 s->world.party.mapIndex=map8;s->world.party.mapX=18;s->world.party.mapY=29;s->world.party.direction=3;
 for(int h=0;h<s->world.party.championCount;h++){
  s->world.party.champions[h].hp.current=s->world.party.champions[h].hp.maximum;
  s->world.party.champions[h].mana.current=s->world.party.champions[h].mana.maximum;
 }
 struct PartyState_Compat approach=s->world.party;struct MovementResult_Compat edge;struct StairsTransitionResult_Compat up;
 if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&approach,MOVE_FORWARD,&edge)||
    edge.newMapIndex!=map8||edge.newMapX!=17||edge.newMapY!=29)return 0;
 approach.mapX=edge.newMapX;approach.mapY=edge.newMapY;approach.direction=edge.newDirection;
 if(!F0705_MOVEMENT_ResolveStairsTransition_Compat(s->world.dungeon,&approach,&up)||
    !up.transitioned||!up.stairUp||up.toMapIndex!=map7||up.newMapX!=9||up.newMapY!=23)return 0;
 fprintf(stderr,"Map8 CHEAT approach at18,29,d3; original G stair resolves to map7 Z area9,23,d%d\n",up.newDirection);
 if(M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)==M11_GAME_INPUT_IGNORED||
    s->world.party.mapIndex!=map7||s->world.party.mapX!=9||s->world.party.mapY!=23)return 0;
 memcpy(before7,s->world.dungeon->tiles[map7].squareData,
        (size_t)s->world.dungeon->maps[map7].width*s->world.dungeon->maps[map7].height);
 unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,map7,9,22);
 int guard=0;
 while(thing!=THING_NONE&&thing!=THING_ENDOFLIST&&guard++<128){
  if(THING_GET_TYPE(thing)==THING_TYPE_SENSOR){
   int si=THING_GET_INDEX(thing);if(si<s->world.things->sensorCount){
    const struct DungeonSensor_Compat *v=&s->world.things->sensors[si];
    fprintf(stderr,"Map7 Z candidate sensor%d at9,22 packedCell%d type%d data%d effect%d once%d value%d local%d target%d,%d targetCell%d\n",
     si,THING_GET_CELL(thing),v->sensorType,v->sensorData,v->effect,v->onceOnly,v->value,v->localEffect,v->targetMapX,v->targetMapY,v->targetCell);
   }
  }
  thing=F0512_DUNGEON_GetThingNext_Compat(s->world.things,thing);
 }
 fprintf(stderr,"Map7 Z stair landing accepted map%d pose%d,%d,d%d sensors611/317=%d/%d\n",s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.things->sensorCount>611,s->world.things->sensorCount>317);
 if(getenv("FIRESTAFF_TEST_DM1_LEVEL9_CLEAR_MAP7_GROUPS")){
  int cleared=0;
  for(int gi=0;gi<s->world.things->groupCount;gi++){
   int gx=-1,gy=-1;
   if(locate_group(s,gi,&gx,&gy,NULL)!=map7)continue;
   int alive=0;
   for(int h=0;h<4;h++)alive|=s->world.things->groups[gi].health[h]>0;
   if(!alive)continue;
   for(int h=0;h<4;h++)s->world.things->groups[gi].health[h]=0;
   cleared++;
  }
  fprintf(stderr,"Map7 test cheat defeated %d original groups; ordinary movement remains active\n",cleared);
 }
 int sideAction=-1;
 int naturalSideRoute=dm1fd_plan_square(s,map7,8,22,&sideAction,0);
 int liveMap7Groups=0;for(int gi=0;gi<s->world.things->groupCount;gi++)if(s->world.things->groups[gi].health[0]&&locate_group(s,gi,NULL,NULL,NULL)==map7)liveMap7Groups++;
 fprintf(stderr,"Map7 Z west-side natural route planner=%d firstAction%d liveGroups%d\n",naturalSideRoute,sideAction,liveMap7Groups);
 if(getenv("FIRESTAFF_TEST_DM1_LEVEL9_CLEAR_MAP7_GROUPS")){
  for(int x=0;x<s->world.dungeon->maps[map7].width;x++)
   for(int y=0;y<s->world.dungeon->maps[map7].height;y++){
    unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,map7,x,y);
    int guard=0;
    while(thing!=THING_NONE&&thing!=THING_ENDOFLIST&&guard++<128){
     if(THING_GET_TYPE(thing)==THING_TYPE_SENSOR){
      int si=THING_GET_INDEX(thing);
      if(si<s->world.things->sensorCount&&s->world.things->sensors[si].sensorType==3&&
         dm1fd_plan_square(s,map7,x,y,NULL,0)){
       const struct DungeonSensor_Compat *sensor=&s->world.things->sensors[si];
       fprintf(stderr,"Map7 G-landing reachable floor sensor%d at%d,%d effect%d delay%d target%d,%d\n",
        si,x,y,sensor->effect,sensor->value,sensor->targetMapX,sensor->targetMapY);
      }
     }
     thing=F0512_DUNGEON_GetThingNext_Compat(s->world.things,thing);
    }
   }
 }
 /* First try the side approach using ordinary live-group-aware movement.
  * Only orientation is forced afterward so the click can be isolated. */
 int naturalSideWalk=dm1fd_walk_to_square(s,map7,8,22);
 fprintf(stderr,"Map7 Z west-side ordinary walk=%d pose%d,%d,d%d; cell3 click orientation is east\n",naturalSideWalk,s->world.party.mapX,s->world.party.mapY,s->world.party.direction);
 if(!naturalSideWalk){s->world.party.mapIndex=map7;s->world.party.mapX=8;s->world.party.mapY=22;}
 s->world.party.direction=1;
 M11_GameView_Draw(s,fb,320,200);uint32_t tick=s->world.gameTick;
 int clicked=dm1heal_click_wall(s,fb);
 for(int n=0;clicked&&n<1;n++)if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)break;
 fprintf(stderr,"Map7 Z wall-button rendered click%d tick%u->%u tile8,21=%02x sensor611=%u sensor317=%u\n",clicked,tick,s->world.gameTick,s->world.dungeon->tiles[map7].squareData[8*s->world.dungeon->maps[map7].height+21],s->world.things->sensors[611].value,s->world.things->sensors[317].value);
 if(getenv("FIRESTAFF_TEST_DM1_LEVEL9_G_CHAMBER_ENTRY_ONLY")){
  s->world.party.mapX=8;s->world.party.mapY=22;s->world.party.direction=0;
  unsigned char beforeEntry[32*32];
  size_t entryMapBytes=(size_t)s->world.dungeon->maps[map7].width*s->world.dungeon->maps[map7].height;
  memcpy(beforeEntry,s->world.dungeon->tiles[map7].squareData,entryMapBytes);
  int entered=M11_GameView_HandleInput(s,M12_MENU_INPUT_UP);
  uint32_t entryTick=s->world.gameTick;
  for(int wait=0;wait<4;wait++)(void)M11_GameView_AdvanceIdleTick(s);
  fprintf(stderr,"Map7 G chamber ordinary entry tick%u->%u C001 sensors:",entryTick,s->world.gameTick);
  unsigned short entryThing=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,map7,8,21);
  int entryGuard=0;
  while(entryThing!=THING_NONE&&entryThing!=THING_ENDOFLIST&&entryGuard++<128){
   if(THING_GET_TYPE(entryThing)==THING_TYPE_SENSOR){
    int si=THING_GET_INDEX(entryThing);
    if(si<s->world.things->sensorCount&&s->world.things->sensors[si].sensorType==3)
     fprintf(stderr," %d(delay%d effect%d target%d,%d)",si,s->world.things->sensors[si].value,
      s->world.things->sensors[si].effect,s->world.things->sensors[si].targetMapX,
      s->world.things->sensors[si].targetMapY);
   }
   entryThing=F0512_DUNGEON_GetThingNext_Compat(s->world.things,entryThing);
  }
  fputc('\n',stderr);
  for(int x=0;x<s->world.dungeon->maps[map7].width;x++)
   for(int y=0;y<s->world.dungeon->maps[map7].height;y++){
    unsigned char old=beforeEntry[x*s->world.dungeon->maps[map7].height+y];
    unsigned char now=s->world.dungeon->tiles[map7].squareData[x*s->world.dungeon->maps[map7].height+y];
    if(old!=now)fprintf(stderr,"Map7 G entry tile%d,%d %02x->%02x\n",x,y,old,now);
   }
  for(int q=0;q<dm1wt_event_rows(s);q++){
   struct TimelineEvent_Compat payload;if(!dm1wt_event_at(s,q,&payload))continue;
   const struct TimelineEvent_Compat *event=&payload;
   if(event->kind==TIMELINE_EVENT_SQUARE_STATE&&event->mapIndex==map7)
    fprintf(stderr,"Map7 G entry pending square event due%u target%d,%d effect%d cell%d\n",
     event->fireAtTick,event->mapX,event->mapY,event->aux1,event->cell);
  }
  int plateAction=-1,plateTerrainAction=-1;
  int plateRoute=dm1fd_plan_square(s,map7,14,20,&plateAction,0);
  int plateTerrain=dm1fd_plan_square(s,map7,14,20,&plateTerrainAction,1);
  fprintf(stderr,"Map7 G chamber entry%d pose%d:%d,%d,d%d tile%02x A-plate route live%d action%d terrain%d action%d\n",
   entered,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,
   s->world.dungeon->tiles[map7].squareData[8*s->world.dungeon->maps[map7].height+21],
   plateRoute,plateAction,plateTerrain,plateTerrainAction);
  int chamberEntryOK=clicked&&entered!=M11_GAME_INPUT_IGNORED&&s->world.party.mapIndex==map7&&
   s->world.party.mapX==8&&s->world.party.mapY==21&&
   s->world.dungeon->tiles[map7].squareData[8*s->world.dungeon->maps[map7].height+21]==0xc4;
  if(chamberEntryOK){
   static const struct {int sensor,approachX,approachY,targetX,targetY;} routeSensors[]={
    {397,10,25,11,24},{250,17,25,15,24}
   };
   for(int si=0;si<2;si++){
    const int sx=routeSensors[si].approachX,sy=routeSensors[si].approachY;
    const int tx=routeSensors[si].targetX,ty=routeSensors[si].targetY;
    int action=-1,reachable=dm1fd_plan_square(s,map7,sx,sy,&action,0);
    unsigned char before=s->world.dungeon->tiles[map7].squareData[
     tx*s->world.dungeon->maps[map7].height+ty];
    fprintf(stderr,"Map7 G wall-sensor approach%d at%d,%d reachable%d firstAction%d target%d,%d before%02x\n",
     routeSensors[si].sensor,sx,sy,reachable,action,tx,ty,before);
   }
  }
  /* Diagnostic continuation: visit a bounded number of currently reachable
   * C001 plates with ordinary M11 movement. ReDMCSB MOVESENS.C:F0276:1663–1671
   * checks party-entry triggers; F0272:1191–1207 schedules remote effects.
   * This is not a route assertion: record candidate plates, matching queued
   * effects and map deltas to distinguish unreachable from blocked plates. */
  int visited[8],visitedCount=0;
  while(visitedCount<8){
   int selected=-1,sx=-1,sy=-1;
   for(int x=0;x<s->world.dungeon->maps[map7].width&&selected<0;x++)
    for(int y=0;y<s->world.dungeon->maps[map7].height&&selected<0;y++){
     unsigned short sensorThing=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,map7,x,y);
     int guard=0;
     while(sensorThing!=THING_NONE&&sensorThing!=THING_ENDOFLIST&&guard++<128){
      if(THING_GET_TYPE(sensorThing)==THING_TYPE_SENSOR){
       int si=THING_GET_INDEX(sensorThing),seen=0;
       for(int n=0;n<visitedCount;n++)seen|=visited[n]==si;
       if(!seen&&!(x==s->world.party.mapX&&y==s->world.party.mapY)&&
          si<s->world.things->sensorCount&&
          s->world.things->sensors[si].sensorType==3&&
          dm1fd_plan_square(s,map7,x,y,NULL,0)){selected=si;sx=x;sy=y;break;}
      }
      sensorThing=F0512_DUNGEON_GetThingNext_Compat(s->world.things,sensorThing);
     }
    }
   if(selected<0){fprintf(stderr,"Map7 G chamber no reachable C001 candidate; census all sensors and special tiles\n");dm1fd_report_frontier(s,map7);break;}
   visited[visitedCount++]=selected;
   struct DungeonSensor_Compat sensor=s->world.things->sensors[selected];
   unsigned char beforeSensor[32*32];
   size_t mapBytes=(size_t)s->world.dungeon->maps[map7].width*s->world.dungeon->maps[map7].height;
   memcpy(beforeSensor,s->world.dungeon->tiles[map7].squareData,mapBytes);
   int groupsOnSensor=0;
   unsigned short occupant=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,map7,sx,sy);
   int guard=0;
   while(occupant!=THING_NONE&&occupant!=THING_ENDOFLIST&&guard++<128){
    if(THING_GET_TYPE(occupant)==THING_TYPE_GROUP){
     int gi=THING_GET_INDEX(occupant);groupsOnSensor++;
     if(gi<s->world.things->groupCount)
      fprintf(stderr,"Map7 C001 candidate%d linked group%d hp%u/%u/%u/%u\n",selected,gi,
       s->world.things->groups[gi].health[0],s->world.things->groups[gi].health[1],
       s->world.things->groups[gi].health[2],s->world.things->groups[gi].health[3]);
    }
    occupant=F0512_DUNGEON_GetThingNext_Compat(s->world.things,occupant);
   }
   uint32_t triggerTick=s->world.gameTick;
   int walked=(s->world.party.mapX==sx&&s->world.party.mapY==sy)?0:dm1fd_walk_to_square(s,map7,sx,sy);
   fprintf(stderr,"Map7 C001 route candidate%d at%d,%d walk%d groups%d tick%u->%u delay%d effect%d target%d,%d\n",
    selected,sx,sy,walked,groupsOnSensor,triggerTick,s->world.gameTick,sensor.value,sensor.effect,sensor.targetMapX,sensor.targetMapY);
   if(!walked)continue;
   int sensorDueWait=0,matchingEvents=0,overBoundEvents=0;
   for(int q=0;q<dm1wt_event_rows(s);q++){
    struct TimelineEvent_Compat payload;if(!dm1wt_event_at(s,q,&payload))continue;
    const struct TimelineEvent_Compat *event=&payload;
    if(event->kind==TIMELINE_EVENT_SQUARE_STATE&&event->mapIndex==map7&&
       event->mapX==sensor.targetMapX&&event->mapY==sensor.targetMapY&&
       dm1fd_sensor_event_effect_matches(sensor.effect,event->aux1)){
     int32_t remaining=(int32_t)(event->fireAtTick-s->world.gameTick);matchingEvents++;
     if(remaining>0&&remaining<=1024&&remaining>sensorDueWait)sensorDueWait=remaining;
     else if(remaining<=0&&sensorDueWait==0)sensorDueWait=1;
     else if(remaining>1024){overBoundEvents++;fprintf(stderr,"Map7 C001 pending event exceeds wait bound target%d,%d due%u effect%d remaining%d bound1024\n",event->mapX,event->mapY,event->fireAtTick,event->aux1,remaining);}
     fprintf(stderr,"Map7 C001 pending matching target%d,%d due%u effect%d cell%d\n",
      event->mapX,event->mapY,event->fireAtTick,event->aux1,event->cell);
     }
   }
   fprintf(stderr,"Map7 C001 sensor%d resolved-effect pending events%d beyond bound%d wait ticks%d\n",selected,matchingEvents,overBoundEvents,sensorDueWait);
   int advancedTicks=0;
   for(;advancedTicks<sensorDueWait;advancedTicks++)
    if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED){fprintf(stderr,"Map7 C001 sensor%d idle tick ignored after%d/%d\n",selected,advancedTicks,sensorDueWait);break;}
   fprintf(stderr,"Map7 C001 sensor%d actual wait ticks%d gameTick%u\n",selected,advancedTicks,s->world.gameTick);
   for(int x=0;x<s->world.dungeon->maps[map7].width;x++)
    for(int y=0;y<s->world.dungeon->maps[map7].height;y++){
     unsigned char old=beforeSensor[x*s->world.dungeon->maps[map7].height+y];
     unsigned char now=s->world.dungeon->tiles[map7].squareData[x*s->world.dungeon->maps[map7].height+y];
     if(old!=now)fprintf(stderr,"Map7 C001 route candidate%d tile%d,%d %02x->%02x\n",selected,x,y,old,now);
    }
   int actionAfter=-1,routeAfter=dm1fd_plan_square(s,map7,14,20,&actionAfter,0);
   fprintf(stderr,"Map7 C001 sensor%d A-plate live route%d firstAction%d pose%d,%d\n",
    selected,routeAfter,actionAfter,s->world.party.mapX,s->world.party.mapY);
   if(routeAfter&&!dm1fd_walk_to_square(s,map7,14,20))
    fprintf(stderr,"Map7 C001 sensor%d A-plate route failed during ordinary M11 walk\n",selected);
  }
  return chamberEntryOK;
 }
 struct PartyState_Compat passage=s->world.party;struct MovementResult_Compat passageEdge={0};
 passage.mapX=8;passage.mapY=22;passage.direction=0;
 int opened=F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&passage,MOVE_FORWARD,&passageEdge)&&
  passageEdge.newMapIndex==map7&&passageEdge.newMapX==8&&passageEdge.newMapY==21;
 fprintf(stderr,"Map7 Z wall passage forward probe=%d at8,22,N -> map%d,%d,%d byte%02x\n",opened,passageEdge.newMapIndex,passageEdge.newMapX,passageEdge.newMapY,s->world.dungeon->tiles[map7].squareData[8*s->world.dungeon->maps[map7].height+21]);
 for(int x=0;x<s->world.dungeon->maps[map7].width;x++)for(int y=0;y<s->world.dungeon->maps[map7].height;y++){
  unsigned char a=before7[x*s->world.dungeon->maps[map7].height+y];
  unsigned char b=s->world.dungeon->tiles[map7].squareData[x*s->world.dungeon->maps[map7].height+y];
  if(a!=b)fprintf(stderr,"Map7 Z button changed tile%d,%d %02x->%02x\n",x,y,a,b);
 }
 /* Take the reciprocal stair with a second explicit approach-pose cheat. */
 s->world.party.mapIndex=map7;s->world.party.mapX=9;s->world.party.mapY=24;s->world.party.direction=0;
 struct PartyState_Compat downFrom=s->world.party;struct MovementResult_Compat downEdge;struct StairsTransitionResult_Compat down;
 if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&downFrom,MOVE_FORWARD,&downEdge)||
    downEdge.newMapIndex!=map7||downEdge.newMapX!=9||downEdge.newMapY!=23)return 0;
 downFrom.mapX=downEdge.newMapX;downFrom.mapY=downEdge.newMapY;downFrom.direction=downEdge.newDirection;
 if(!F0705_MOVEMENT_ResolveStairsTransition_Compat(s->world.dungeon,&downFrom,&down)||
    !down.transitioned||down.stairUp||down.toMapIndex!=map8||down.newMapX!=17||down.newMapY!=29)return 0;
 if(M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)==M11_GAME_INPUT_IGNORED||
    s->world.party.mapIndex!=map8||s->world.party.mapX!=17||s->world.party.mapY!=29)return 0;
 if(getenv("FIRESTAFF_TEST_DM1_LEVEL9_UP_BUTTON")){
  int chestAction=-1,pitAction=-1;
  int chestTerrainAction=-1,pitTerrainAction=-1;
  int liveMap8Groups=0;for(int gi=0;gi<s->world.things->groupCount;gi++)if(s->world.things->groups[gi].health[0]&&locate_group(s,gi,NULL,NULL,NULL)==map8)liveMap8Groups++;
  int chestRoute=dm1fd_plan_square(s,map8,28,0,&chestAction,0);
  int pitRoute=dm1fd_plan_square(s,map8,9,7,&pitAction,0);
  int chestTerrain=dm1fd_plan_square(s,map8,28,0,&chestTerrainAction,1);
  int pitTerrain=dm1fd_plan_square(s,map8,9,7,&pitTerrainAction,1);
  fprintf(stderr,"Map8 returned-party route probe pose%d,%d,d%d liveGroups%d chest28,0=%d first%d terrain=%d first%d pit9,7=%d first%d terrain=%d first%d\n",
   s->world.party.mapX,s->world.party.mapY,s->world.party.direction,liveMap8Groups,chestRoute,chestAction,chestTerrain,chestTerrainAction,pitRoute,pitAction,pitTerrain,pitTerrainAction);
 }
 for(int x=0;x<s->world.dungeon->maps[map8].width;x++)for(int y=0;y<s->world.dungeon->maps[map8].height;y++){
  unsigned char a=before8[x*s->world.dungeon->maps[map8].height+y];
  unsigned char b=s->world.dungeon->tiles[map8].squareData[x*s->world.dungeon->maps[map8].height+y];
  if(a!=b)fprintf(stderr,"Map8 Z button changed tile%d,%d %02x->%02x\n",x,y,a,b);
 }
 s->world.party.mapIndex=map8;s->world.party.mapX=10;s->world.party.mapY=23;s->world.party.direction=1;
 for(int h=0;h<s->world.party.championCount;h++){
  s->world.party.champions[h].hp.current=s->world.party.champions[h].hp.maximum;
  s->world.party.champions[h].mana.current=s->world.party.champions[h].mana.maximum;
 }
 return opened;
}
/* Open the reachable west-side Level 9 button door using its rendered wall
 * control, then prove the ordinary door animation completes. */
static int dm1fd_map8_open_west_button_door(M11_GameViewState *s,unsigned char *fb)
{
 const int map=8,doorX=8,doorY=23,doorIndex=97;
 unsigned char *tile=&s->world.dungeon->tiles[map].squareData[
  doorX*s->world.dungeon->maps[map].height+doorY];
 FD_REQUIRE(s->world.party.mapIndex==map&&*tile==0x94&&
  doorIndex<s->world.things->doorCount&&s->world.things->doors[doorIndex].button==1,
  "the original west-side door is closed and exposes its native clickable button");
 FD_REQUIRE(dm1fd_walk_to_square(s,map,7,23),
  "ordinary live-group-aware movement reaches the west face of Door97 without crossing Ruster");
 FD_REQUIRE(dm1cavern_face(s,1)&&dm1wt_poison(s),
  "ordinary turn faces the original Door97 button and advances native survival state");
 M11_GameView_Draw(s,fb,320,200);uint32_t tick=s->world.gameTick;
 /* D1C's native door-button rectangle is screen x160..175,y77..85;
  * the wall-ornament rectangle at x96..127 is a different hit target. */
 FD_REQUIRE(dm1heal_click(s,fb,167,81),
  "ordinary rendered D1C input clicks the actual Door97 button");
 for(int wait=0;wait<64&&(*tile&7)!=0;wait++)
  FD_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),
   "native Door97 animation and champion poison continue during ordinary idle ticks");
 FD_REQUIRE((*tile&7)==0&&dm1iron_party_alive(s),
  "the original Door97 button opens its own door while all three heroes remain alive");
 fprintf(stderr,"Map8 original button Door%d,%d index%d open tick%u->%u HP%u/%u/%u\n",
  doorX,doorY,doorIndex,tick,s->world.gameTick,s->world.party.champions[0].hp.current,
  s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
 FD_REQUIRE(dm1fd_walk_to_square(s,map,10,23),
  "ordinary movement crosses the actually opened west button door to the far side of the pocket");
 fprintf(stderr,"Map8 west-door far side party%d,%d,d%d GT%u HP%u/%u/%u\n",
  s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,
  s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,
  s->world.party.champions[2].hp.current);
 unsigned short item=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,map,10,23);
 int guard=0,foundScroll=0;
 while(item!=THING_NONE&&item!=THING_ENDOFLIST&&guard++<128){
  if(THING_GET_TYPE(item)==THING_TYPE_SCROLL){
   unsigned short scrollThing=item;int scrollIndex=THING_GET_INDEX(item);char text[512];int decoded=-1;
   if(scrollIndex<s->world.things->scrollCount)
    decoded=F0508_DUNGEON_DecodeTextStringThing_Compat(s->world.things,
     s->world.things->scrolls[scrollIndex].textStringThingIndex,
     DUNGEON_TEXT_TYPE_SCROLL|DUNGEON_TEXT_MASK_DECODE_EVEN_IF_INVISIBLE,text,sizeof(text));
   fprintf(stderr,"Map8 west-pocket scroll thing%04x index%d textIndex%d decoded%d: %s\n",
    item,scrollIndex,scrollIndex<s->world.things->scrollCount?
    s->world.things->scrolls[scrollIndex].textStringThingIndex:-1,decoded,
    decoded>=0?text:"<decode failed>");
   FD_REQUIRE(scrollThing==0x9c0d&&decoded==27&&
    strcmp(text,"LIGHTNING BOLT\n\nOH KATH RA.")==0,
    "the original west-pocket scroll decodes to its exact lightning spell and incantation text");
   M11_GameView_Draw(s,fb,320,200);
   int pickupResult=M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM);
   fprintf(stderr,"Map8 scroll pickup result%d hand%04x floor%d owners%d poison%d HP%u/%u/%u\n",
    pickupResult,DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s),
    chain_has(s,map,10,23,scrollThing),dm1cavern_owners(s,scrollThing),dm1wt_poison(s),
    s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,
    s->world.party.champions[2].hp.current);
   FD_REQUIRE(pickupResult!=M11_GAME_INPUT_IGNORED&&
    (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==(scrollThing&0x3fff)&&
    !chain_has(s,map,10,23,scrollThing)&&dm1cavern_owners(s,scrollThing)==1&&dm1wt_poison(s),
    "ordinary pickup transfers the original Lightning Bolt scroll from the floor into one live party owner");
   int inventoryOpen=dm1heal_open_inventory(s,fb,s->world.party.activeChampionIndex);
   int eyeCommand=DM1_V1_MouseRoutes_CommandForScreenPointPc34Compat(
    DM1_V1_MOUSE_LIST_INVENTORY_PC34,20,54,M11_DM1_MOUSE_MASK_LEFT,NULL,NULL);
   const struct M11_Dm1CurrentMouseProvider mouseProvider={dm1fd_eye_current_mouse,&dm1fd_eye_mouse};
   const struct M11_Dm1SourceHoldClockProvider clockProvider={dm1fd_eye_host_clock,&dm1fd_eye_mouse};
   dm1fd_eye_mouse=(struct M11_Dm1CurrentMouseState){20,54,M11_DM1_MOUSE_MASK_LEFT};
   M11_GameView_BindDm1CurrentMouse(s,&mouseProvider);
   int clockBound=M11_GameView_BindDm1SourceHoldClock(s,&clockProvider);
   M11_GameView_Draw(s,fb,320,200);
   uint32_t eyeTick=s->world.gameTick;
   uint32_t eyeRng=s->world.masterRng.seed;
   int eyeClick=inventoryOpen&&
    M11_GameView_HandlePointerButton(s,20,54,M11_DM1_MOUSE_MASK_LEFT)!=M11_GAME_INPUT_IGNORED;
   if(M11_GameView_UsesDm1SourceCommandQueue(s))
    for(int q=0;q<64&&s->dm1V1MovementPipeline.commandQueue.count;q++)
     (void)M11_GameView_PollDm1SourceCommands(s);
   fprintf(stderr,"Map8 eye hold setup bound%d current%d clock%d click%d inventory%d command%d queue%d pending%d remaining%u\n",
    clockBound,s->dm1CurrentMouse.readCurrent!=NULL,s->dm1SourceHoldClockValid,eyeClick,
    s->inventoryPanelActive,eyeCommand,s->dm1V1MovementPipeline.commandQueue.count,
    s->dm1EyeDelayPending,s->dm1EyeDelayRemaining);
   FD_REQUIRE(clockBound&&eyeClick&&s->dm1EyeDelayPending&&s->dm1EyeDelayRemaining==8,
    "the real inventory eye press begins its eight-edge source VGA hold");
   Uint64 eyeStart=SDL_GetTicks();
   while(s->dm1EyeDelayPending&&SDL_GetTicks()-eyeStart<500u){
    SDL_Delay(2u);
    (void)M11_GameView_PollDm1SourceHoldClock(s);
   }
   int panelDecode=DM1_V1_M11Runtime_DecodeInventoryActionHandScrollTextPc34Compat(s,text,sizeof(text));
   fprintf(stderr,"Map8 scroll read inventory%d command%d click%d queue%d delay%d/%u panel%d thing%04x decode%d text[%s] detail[%s]\n",
    s->inventoryPanelActive,eyeCommand,eyeClick,s->dm1V1MovementPipeline.commandQueue.count,
    s->dm1EyeDelayPending,s->dm1EyeDelayRemaining,
    s->v1ScrollPanelActive,s->v1ScrollPanelThing,panelDecode,panelDecode?text:"<none>",s->inspectDetail);
   FD_REQUIRE(!s->dm1EyeDelayPending&&s->world.gameTick==eyeTick&&s->world.masterRng.seed==eyeRng&&
    s->v1ScrollPanelActive&&s->v1ScrollPanelThing==scrollThing&&
    panelDecode&&strcmp(text,"LIGHTNING BOLT\n\nOH KATH RA.")==0,
    "the ordinary inventory eye opens this scroll's native text panel without casting a spell");
   dm1fd_eye_mouse.buttons=0;
   (void)M11_GameView_HandlePointerButtonRelease(s,20,54,M11_DM1_MOUSE_MASK_LEFT);
   if(M11_GameView_UsesDm1SourceCommandQueue(s))
    for(int q=0;q<64&&s->dm1V1MovementPipeline.commandQueue.count;q++)
     (void)M11_GameView_PollDm1SourceCommands(s);
   M11_GameView_BindDm1CurrentMouse(s,NULL);
   FD_REQUIRE(!s->v1ScrollPanelActive&&
    (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==(scrollThing&0x3fff),
    "releasing the eye closes its temporary text panel and keeps the scroll in hand");
   fprintf(stderr,"Map8 player-read scroll Air skill CHANI/IAIDO/WUUF=%d/%d/%d mana=%u/%u/%u\n",
    M11_GameView_GetSkillLevel(s,0,17),M11_GameView_GetSkillLevel(s,1,17),
    M11_GameView_GetSkillLevel(s,2,17),s->world.party.champions[0].mana.current,
    s->world.party.champions[1].mana.current,s->world.party.champions[2].mana.current);
   FD_REQUIRE(dm1gem_store(s,fb)&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
    dm1cavern_owners(s,scrollThing)==1&&dm1wt_poison(s),
    "ordinary inventory storage keeps the exact read scroll carried by the party");
   foundScroll=1;
   if(getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_DOOR132_ONLY")||
      getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_SENSOR252_ONLY")||
      getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_CHEST_ONLY")||
      getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_GEM_ONLY")||
      getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_DOOR98_ONLY")||
      (getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_STAIR_ONLY")||getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_RETURN_ONLY"))){
    if(getenv("FIRESTAFF_TEST_DM1_MAP8_DOOR122_NATIVE_ROUTE")){
     FD_REQUIRE(dm1fd_prepare_ya(s,fb,1)&&dm1fd_drink_ya(s,fb,2)&&
      dm1fd_prepare_ya(s,fb,1)&&dm1fd_drink_ya(s,fb,
       getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_AFTER_REST")?1:0),
      "WUUF pays for an original flask of Lo Ya and drinks it through the native mouth");
    } else {
     unsigned hp=s->world.party.champions[0].hp.current;
     FD_REQUIRE(dm1prisoner_prepare_potion(s,fb,1)&&
      dm1cavern_drink_ready_vi(s,fb,0)&&
      s->world.party.champions[0].hp.current>hp,
      "WUUF pays for one original-flask Vi dose after the scroll");
     fprintf(stderr,"Map8 normal post-scroll Vi CHANI HP%u->%u WUUF mana%u T%u\n",
      hp,s->world.party.champions[0].hp.current,
      s->world.party.champions[2].mana.current,s->world.gameTick);
    }
   }

   if(getenv("FIRESTAFF_TEST_DM1_MAP8_DOOR122_NATIVE_ROUTE")){
    fprintf(stderr,"Map8 pre-route food%d/%d/%d water%d/%d/%d HP%u/%u/%u\n",
     s->world.party.champions[0].food,s->world.party.champions[1].food,s->world.party.champions[2].food,
     s->world.party.champions[0].water,s->world.party.champions[1].water,s->world.party.champions[2].water,
     s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
    int fed=0;
    for(int h=0;h<3&&!fed;h++)for(int slot=0;slot<CHAMPION_SLOT_COUNT&&!fed;slot++){
     unsigned short t=s->world.party.champions[h].inventory[slot];
     if(t!=THING_NONE&&THING_GET_TYPE(t)==THING_TYPE_JUNK&&dm1_inventory_food_amount_from_icon_pc34(M11_GameView_GetObjectIconIndexForThing(s,t))>0)
      fed=dm1gem_retrieve(s,fb,t)&&dm1west_eat_cursor(s,fb,t,getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_AFTER_REST")?1:2);
    }
    if(!fed&&dm1heal_open_inventory(s,fb,0)){
     if(!s->v1OpenChestSlotsValid){
      (void)dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND);
      (void)dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND);
     }
     if(s->v1OpenChestSlotsValid&&(s->v1OpenChestThing&0x3fff)==0x2401){
      for(int slot=0;slot<8&&!fed;slot++){
       unsigned short t=s->v1OpenChestSlots[slot];int x,y,w,h;
       if(t==THING_NONE||THING_GET_TYPE(t)!=THING_TYPE_JUNK||dm1_inventory_food_amount_from_icon_pc34(M11_GameView_GetObjectIconIndexForThing(s,t))<=0)continue;
       if(M11_GameView_GetV1ChestSlotBoxZone(slot,&x,&y,&w,&h)&&dm1heal_click(s,fb,x+w/2,33+y+h/2)&&
          DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==t&&dm1heal_close_inventory(s,fb,0))
        fed=dm1west_eat_cursor(s,fb,t,getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_AFTER_REST")?1:2);
      }
     }
     if(s->inventoryPanelActive)(void)dm1heal_close_inventory(s,fb,0);
    }
    fprintf(stderr,"Map8 pre-route targeted native feed%d food%d/%d/%d water%d/%d/%d\n",fed,
     s->world.party.champions[0].food,s->world.party.champions[1].food,s->world.party.champions[2].food,
     s->world.party.champions[0].water,s->world.party.champions[1].water,s->world.party.champions[2].water);
   }
   if(getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_DOOR97_ONLY"))return 1;
   if(getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEST_ROUTE")){
    int action=-1;
    int terrainRoute=dm1fd_plan_square(s,map,9,10,&action,1);
    int liveRoute=dm1fd_plan_square(s,map,9,10,&action,0);
    int walked=liveRoute&&dm1fd_walk_to_square(s,map,9,10);
    fprintf(stderr,"Map8 campaign chest-route start%d,%d,d%d terrainToSensor252=%d live=%d walked=%d end%d,%d,d%d\n",
     10,23,1,terrainRoute,liveRoute,walked,s->world.party.mapX,s->world.party.mapY,s->world.party.direction);
    int stepped=0;
    if(walked&&dm1cavern_face(s,2))
     stepped=M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED;
    for(int wait=0;stepped&&wait<4;wait++)
     if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)break;
    fprintf(stderr,"Map8 campaign chest-route sensor252 step=%d sensor=%d pit28,0=%02x chest-at-pit=%d\n",
     stepped,s->world.things->sensors[252].value,
     s->world.dungeon->tiles[map].squareData[28*s->world.dungeon->maps[map].height],
     chain_has(s,map,9,7,0x2405u));
   }
   if(getenv("FIRESTAFF_TEST_DM1_LEVEL9_UP_BUTTON"))
    FD_REQUIRE(dm1fd_probe_level9_g_to_level8_z(s,fb),
     "cheated Level 9 up-stair probe records Level 8 wall input and reciprocal stair");
   if(getenv("FIRESTAFF_TEST_DM1_LEVEL9_UP_BUTTON")&&
      !getenv("FIRESTAFF_TEST_DM1_LEVEL9_GEM_ROUTE"))return 1;
   {
    unsigned char *door122=&s->world.dungeon->tiles[map].squareData[3*s->world.dungeon->maps[map].height+22];
    int approach=getenv("FIRESTAFF_TEST_DM1_MAP8_DOOR122_NATIVE_ROUTE")?dm1fd_map8_door122_route(s,fb):dm1fd_walk_to_square(s,map,3,23);
    if(!approach&&(getenv("FIRESTAFF_TEST_DM1_LEVEL9_GEM_ROUTE")||
                   getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEST_ROUTE"))){
     int terrainAction=-1,liveAction=-1,g70x=-1,g70y=-1;
     int terrain=dm1fd_plan_square(s,map,3,23,&terrainAction,1);
     int live=dm1fd_plan_square(s,map,3,23,&liveAction,0);
     int g70map=locate_group(s,70,&g70x,&g70y,NULL);
     fprintf(stderr,"Map8 Door122 natural approach blocked terrain%d first%d live%d first%d group70 map%d at%d,%d HP%u party%d,%d,d%d GT%u\n",
      terrain,terrainAction,live,liveAction,g70map,g70x,g70y,
      s->world.things->groups[70].health[0],s->world.party.mapX,s->world.party.mapY,
      s->world.party.direction,s->world.gameTick);
     /* Group70 patrols the single-file west passage. Wait outside its
      * sector, then use ordinary movement only when the live path clears. */
     struct DM1CreatureInfo_Compat groupInfo;
     int hasGroupInfo=F0890d_ORCH_GetCreatureInfoForWorld_Compat(&s->world,
      s->world.things->groups[70].creatureType,&groupInfo);
     int cadence=hasGroupInfo?groupInfo.movementTicks:32;
     int waitLimit=cadence>0&&cadence<255?cadence*16:0;
     if(waitLimit>512)waitLimit=512;
     if(waitLimit<64&&cadence<255)waitLimit=64;
     int lastGroupX=g70x,lastGroupY=g70y,lastGroupMap=g70map;
     fprintf(stderr,"Map8 Door122 group70 source movement cadence%d waitLimit%d\n",cadence,waitLimit);
     for(int wait=0;terrain&&wait<waitLimit&&!approach&&dm1iron_party_alive(s)&&dm1wt_poison(s);wait++){
      if(dm1fd_plan_square(s,map,3,23,NULL,0))
       approach=dm1fd_walk_to_square(s,map,3,23);
      else if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)break;
      {
       int px=-1,py=-1,pm=locate_group(s,70,&px,&py,NULL);
       if(px!=lastGroupX||py!=lastGroupY||pm!=lastGroupMap||wait%64==63){
       fprintf(stderr,"Map8 Door122 patrol wait%d group70 map%d at%d,%d party%d,%d GT%u HP%u/%u/%u\n",
        wait+1,pm,px,py,s->world.party.mapX,s->world.party.mapY,s->world.gameTick,
        s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,
        s->world.party.champions[2].hp.current);
       }
       lastGroupX=px;lastGroupY=py;lastGroupMap=pm;
      }
     }
     g70map=locate_group(s,70,&g70x,&g70y,NULL);
     fprintf(stderr,"Map8 Door122 natural approach result%d group70 map%d at%d,%d party%d,%d,d%d GT%u HP%u/%u/%u\n",
      approach,g70map,g70x,g70y,s->world.party.mapX,s->world.party.mapY,
      s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,
      s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
    }
    int opened=0;
    fprintf(stderr,"Map8 alternate stair route Door122 south approach=%d party%d,%d,d%d DoorState%d group70map%d group71map%d group73map%d\n",
     approach,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,*door122&7,
     locate_group(s,70,NULL,NULL,NULL),locate_group(s,71,NULL,NULL,NULL),locate_group(s,73,NULL,NULL,NULL));
    if(approach&&(*door122&7)==4&&s->world.things->doors[122].button==1&&dm1cavern_face(s,0)){
     M11_GameView_Draw(s,fb,320,200);
     opened=dm1heal_click(s,fb,167,81);
     for(int wait=0;opened&&wait<64&&(*door122&7);wait++)
      if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||!dm1wt_poison(s))break;
     fprintf(stderr,"Map8 alternate stair route Door122 rendered north-button click%d state%d\n",opened,*door122&7);
    }
    if(opened&&(*door122&7)==0){
     unsigned char *door132=&s->world.dungeon->tiles[map].squareData[7*s->world.dungeon->maps[map].height+12];
     int northAction=-1,northLiveAction=-1;
     int northTerrain=dm1fd_plan_square(s,map,3,21,&northAction,1);
     int northLive=dm1fd_plan_square(s,map,3,21,&northLiveAction,0);
     struct PartyState_Compat northProbe=s->world.party;struct MovementResult_Compat northEdge;
     int edgeForward=F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&northProbe,MOVE_FORWARD,&northEdge);
     fprintf(stderr,"Map8 alternate stair route north edge try%d result%d to%d:%d,%d state%d\n",
      edgeForward,edgeForward?northEdge.resultCode:-1,edgeForward?northEdge.newMapIndex:-1,
      edgeForward?northEdge.newMapX:-1,edgeForward?northEdge.newMapY:-1,*door122&7);
     int northOf122=dm1fd_walk_to_square(s,map,3,21);
     int westOpened=0;
     if(northOf122&&getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_AFTER_REST")){
      int west=dm1fd_walk_to_square(s,map,6,12);

      if(west&&dm1cavern_face(s,1)&&(*door132&7)==4&&s->world.things->doors[132].button){
       M11_GameView_Draw(s,fb,320,200);
       westOpened=dm1heal_click(s,fb,167,81);
       for(int wait=0;westOpened&&wait<64&&(*door132&7);wait++)
        if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||!dm1wt_poison(s))break;
      }
      fprintf(stderr,"Map8 Door132 west-side approach%d click%d state%d pose%d,%d,d%d T%u\n",
       west,westOpened,*door132&7,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);
     }
     int eastOf132=northOf122&&dm1fd_walk_to_square(s,map,8,12);
     if(northOf122&&!eastOf132){
      for(int wait=0;wait<128&&!eastOf132&&dm1iron_party_alive(s)&&dm1wt_poison(s);wait++){
       if(dm1fd_plan_square(s,map,8,12,NULL,0))
        eastOf132=dm1fd_walk_to_square(s,map,8,12);
       else if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)break;
      }
     }
     int g70x=-1,g70y=-1,g71x=-1,g71y=-1,g73x=-1,g73y=-1;
     int g70m=locate_group(s,70,&g70x,&g70y,NULL),g71m=locate_group(s,71,&g71x,&g71y,NULL),g73m=locate_group(s,73,&g73x,&g73y,NULL);
     int freeAction=-1,liveAction=-1;
     int terrainRoute=dm1fd_plan_square(s,map,10,5,&freeAction,1);
     int groupRoute=dm1fd_plan_square(s,map,10,5,&liveAction,0);
     int secondApproach=eastOf132,secondOpen=westOpened;
     fprintf(stderr,"Map8 alternate stair route Door132 east approach=%d party%d,%d,d%d state%d\n",
      secondApproach,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,*door132&7);
     fprintf(stderr,"Map8 alternate stair route eastOf132=%d terrainToStair=%d/%d liveToStair=%d/%d groups70=%d:%d,%d 71=%d:%d,%d 73=%d:%d,%d\n",
      northOf122,terrainRoute,freeAction,groupRoute,liveAction,g70m,g70x,g70y,g71m,g71x,g71y,g73m,g73x,g73y);
     fprintf(stderr,"Map8 alternate stair route northOf122=%d terrain=%d/%d live=%d/%d eastOf132=%d\n",
      northOf122,northTerrain,northAction,northLive,northLiveAction,eastOf132);
     if(secondApproach&&(*door132&7)==4&&s->world.things->doors[132].button==1&&dm1cavern_face(s,3)){
      M11_GameView_Draw(s,fb,320,200);
      secondOpen=dm1heal_click(s,fb,167,81);
      for(int wait=0;secondOpen&&wait<64&&(*door132&7);wait++)
       if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||!dm1wt_poison(s))break;
      fprintf(stderr,"Map8 alternate stair route Door132 east-side rendered button click%d state%d\n",secondOpen,*door132&7);
     }
     if(getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_DIRECT_STAIR_ONLY")&&
        getenv("FIRESTAFF_TEST_DM1_MAP8_DOOR122_NATIVE_ROUTE")&&secondOpen&&(*door132&7)==0){
      int a=-1,x=-1,y=-1;
      int terrain=dm1fd_plan_down_stair(s,8,9,&a,&x,&y,1);
      int live=dm1fd_plan_down_stair(s,8,9,&a,&x,&y,0);
      fprintf(stderr,"Map8 native down-stair plan terrain%d live%d action%d stair%d,%d GT%u\n",
       terrain,live,a,x,y,s->world.gameTick);
      if(!live||!dm1fd_map8_recover_ya(s,fb))return 0;
      int descended=dm1_pc34_floor_descend_real(s,8);
      fprintf(stderr,"Map9 native direct arrival%d map%d:%d,%d GT%u HP%u/%u/%u\n",
       descended,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.gameTick,
       s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
      return descended&&s->world.party.mapIndex==9&&dm1iron_party_alive(s);
     }
     if(getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_DOOR132_ONLY")||
        getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_SENSOR252_ONLY")||
        getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_CHEST_ONLY")||
        getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_GEM_ONLY")||
        getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_DOOR98_ONLY")||
        (getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_STAIR_ONLY")||getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_RETURN_ONLY"))){
      if(getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_SENSOR252_ONLY")||
         getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_CHEST_ONLY")||
         getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_GEM_ONLY")||
         getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_DOOR98_ONLY")||
         (getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_STAIR_ONLY")||getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_RETURN_ONLY"))){
       int walked=dm1fd_walk_to_square(s,map,9,10);
       int stepped=walked&&dm1cavern_face(s,2)&&
        M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED;
       for(int wait=0;stepped&&wait<4;wait++)
        if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)break;
       fprintf(stderr,"Map8 normal sensor252 walked%d stepped%d pose%d,%d,d%d type%d pit=%02x chest%d HP%u/%u/%u T%u\n",
        walked,stepped,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,
        s->world.things->sensors[252].sensorType,
        s->world.dungeon->tiles[map].squareData[28*s->world.dungeon->maps[map].height],
        chain_has(s,map,9,7,0x2405u),s->world.party.champions[0].hp.current,
        s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,
        s->world.gameTick);
       if(getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_CHEST_ONLY")||
          getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_GEM_ONLY")||
          getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_DOOR98_ONLY")||
          (getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_STAIR_ONLY")||getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_RETURN_ONLY"))){
        int toStair=dm1fd_walk_to_square(s,map,11,12);
        int up=toStair&&dm1cavern_face(s,0)&&
         M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED;
        if(!up||!pose(s,7,3,5,0))return 0;
        unsigned restStart=s->world.gameTick;
        int restStarted=getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_AFTER_REST")?1:
         M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&s->resting;
        int restTicks=0;
        for(;restStarted&&restTicks<160&&s->resting&&dm1iron_party_alive(s);restTicks++)
         if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)break;
        if(s->resting)(void)M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE);
        fprintf(stderr,"Map8 normal upper REST started%d T%u->%u elapsed%d HP%u/%u/%u mana%u/%u/%u alive%d pose%d,%d\n",restStarted,restStart,s->world.gameTick,restTicks,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.party.champions[0].mana.current,s->world.party.champions[1].mana.current,s->world.party.champions[2].mana.current,dm1iron_party_alive(s),s->world.party.mapX,s->world.party.mapY);
        if(!restStarted||!dm1iron_party_alive(s))return 0;
        unsigned before0=s->world.party.champions[0].hp.current;
        unsigned before2=s->world.party.champions[2].hp.current;
        unsigned mana1=s->world.party.champions[1].mana.current;
        unsigned mana2=s->world.party.champions[2].mana.current;
        int viWuuf=dm1prisoner_prepare_potion(s,fb,1)&&dm1cavern_drink_ready_vi(s,fb,2);
        int viChani=viWuuf&&dm1prisoner_prepare_potion(s,fb,1)&&dm1cavern_drink_ready_vi(s,fb,0);
        int viIaido=viChani&&dm1heal_vi_resource_loop_for_recipient(s,fb,0,0);
        int viIaido2=viIaido&&dm1heal_vi_resource_loop_for_recipient(s,fb,0,0);
        int viIaido3=viIaido2&&dm1heal_vi_resource_loop_for_recipient(s,fb,0,2);
        fprintf(stderr,"Map8 normal pre-fall Vi WUUF%d CHANI%d IAIDO%d/%d/%d HP%u->%u/%u/%u->%u mana IAIDO%u->%u WUUF%u->%u T%u\n",viWuuf,viChani,viIaido,viIaido2,viIaido3,before0,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,before2,s->world.party.champions[2].hp.current,mana1,s->world.party.champions[1].mana.current,mana2,s->world.party.champions[2].mana.current,s->world.gameTick);
        if(!viIaido3||s->world.party.champions[0].hp.current<=36||s->world.party.champions[2].hp.current<=36)return 0;
        int upper=up&&pose(s,7,3,5,0)&&dm1fd_walk_to_square(s,7,1,2)&&
         dm1cavern_face(s,0);
        int fell=upper&&dm1cavern_wait_step_gate(s)&&
         M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED;
        int chestPickup=0;
        if(fell&&pose(s,map,9,7,0))for(int item=0;item<16&&!chestPickup;item++){
         M11_GameView_Draw(s,fb,320,200);
         if(M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM)==M11_GAME_INPUT_IGNORED)break;
         unsigned short held=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
         chestPickup=(held&0x3fffu)==0x2405u;
         if(!chestPickup&&(held==THING_NONE||!dm1gem_store(s,fb)))break;
        }
        fprintf(stderr,"Map8 normal chest pickup toStair%d up%d upper%d fell%d chest%d pose%d:%d,%d,d%d owner%d floor%d HP%u/%u/%u T%u\n",toStair,up,upper,fell,chestPickup,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,dm1cavern_owners(s,0x2405u),chain_has(s,map,9,7,0x2405u),s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.gameTick);
        if(getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_GEM_ONLY")||
           getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_DOOR98_ONLY")||
           (getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_STAIR_ONLY")||getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_RETURN_ONLY"))){
         if(s->inventoryPanelActive&&!dm1heal_close_inventory(s,fb,s->dm1InventoryChampionOrdinal-1))return 0;
         if(s->world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]!=THING_NONE)
          if(!dm1heal_open_inventory(s,fb,0)||!dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND)||
             !dm1gem_store(s,fb))return 0;
         if(!dm1heal_open_inventory(s,fb,0)||!dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND)||
            !s->v1OpenChestSlotsValid||(s->v1OpenChestThing&0x3fffu)!=0x2405u)return 0;
         int gemSlot=-1;
         for(int n=0;n<8;n++)if((s->v1OpenChestSlots[n]&0x3fffu)==0x2848u)gemSlot=n;
         int gemX=0,gemY=0,gemW=0,gemH=0;
         int gemPickup=gemSlot>=0&&M11_GameView_GetV1ChestSlotBoxZone(gemSlot,&gemX,&gemY,&gemW,&gemH)&&
          dm1heal_click(s,fb,gemX+gemW/2,33+gemY+gemH/2)&&dm1heal_close_inventory(s,fb,0)&&
          (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fffu)==0x2848u&&
          dm1cavern_owners(s,0x2848u)==1;
         fprintf(stderr,"Map8 normal Gem pickup%d slot%d cursor%04x chestOwners%d gemOwners%d HP%u/%u/%u T%u\n",gemPickup,gemSlot,DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s),dm1cavern_owners(s,0x2405u),dm1cavern_owners(s,0x2848u),s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.gameTick);
         if(getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_DOOR98_ONLY")||
            (getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_STAIR_ONLY")||getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_RETURN_ONLY"))){
          unsigned char *door98=&s->world.dungeon->tiles[map].squareData[9*s->world.dungeon->maps[map].height+8];
          int dropped=gemPickup&&M11_GameView_HandleInput(s,M12_MENU_INPUT_DROP_ITEM)!=M11_GAME_INPUT_IGNORED;
          int sensorTriggered=dropped&&chain_has(s,map,9,7,0x2848u)&&s->world.things->sensors[253].sensorType==0;
          for(int wait=0;sensorTriggered&&wait<64&&(*door98&7);wait++)
           if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||!dm1iron_party_alive(s))break;
          int picked=sensorTriggered&&(*door98&7)==0&&
           M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM)!=M11_GAME_INPUT_IGNORED&&
           (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fffu)==0x2848u;
          int crossed=picked&&dm1fd_walk_to_square(s,map,9,9);
          fprintf(stderr,"Map8 normal Door98 dropped%d sensor%d door%d picked%d crossed%d pose%d:%d,%d,d%d gemOwner%d HP%u/%u/%u T%u\n",dropped,sensorTriggered,*door98&7,picked,crossed,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,dm1cavern_owners(s,0x2848u),s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.gameTick);
          if((getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_STAIR_ONLY")||getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_RETURN_ONLY"))){
           int descended=crossed&&dm1_pc34_floor_descend_real(s,map);
           fprintf(stderr,"Map9 normal stair descended%d pose%d:%d,%d,d%d HP%u/%u/%u gemOwner%d T%u\n",descended,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,dm1cavern_owners(s,0x2848u),s->world.gameTick);
           return descended&&s->world.party.mapIndex==9&&dm1iron_party_alive(s)&&
            dm1cavern_owners(s,0x2848u)==1;
          }
          return crossed&&dm1iron_party_alive(s)&&dm1cavern_owners(s,0x2848u)==1;
         }
         return gemPickup&&dm1iron_party_alive(s);
        }
        return foundScroll&&secondOpen&&walked&&stepped&&toStair&&up&&upper&&fell&&
         chestPickup&&pose(s,map,9,7,0)&&dm1cavern_owners(s,0x2405u)==1&&
         !chain_has(s,map,9,7,0x2405u)&&dm1iron_party_alive(s);
       }
       return foundScroll&&secondOpen&&walked&&stepped&&
        s->world.things->sensors[252].sensorType==0&&
        chain_has(s,map,9,7,0x2405u)&&dm1iron_party_alive(s);
      }
      return foundScroll&&secondOpen&&(*door122&7)==0&&(*door132&7)==0&&
       dm1iron_party_alive(s)&&dm1wt_poison(s);
     }
     if(!secondOpen)fprintf(stderr,"Map8 Door132 natural obstruction party%d,%d,d%d terrain%d live%d group73map%d at%d,%d doorState%d HP%u/%u/%u\n",
      s->world.party.mapX,s->world.party.mapY,s->world.party.direction,
      dm1fd_plan_square(s,map,8,12,NULL,1),dm1fd_plan_square(s,map,8,12,NULL,0),
      locate_group(s,73,&g73x,&g73y,NULL),g73x,g73y,*door132&7,
      s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,
      s->world.party.champions[2].hp.current);
     if(getenv("FIRESTAFF_TEST_DM1_LEVEL9_GEM_ROUTE")&&secondOpen&&(*door132&7)==0){
      unsigned char *door133=&s->world.dungeon->tiles[map].squareData[18*s->world.dungeon->maps[map].height+31];
      s->world.party.mapX=17;s->world.party.mapY=31;s->world.party.direction=1;
      for(int h=0;h<s->world.party.championCount;h++){
       s->world.party.champions[h].hp.current=s->world.party.champions[h].hp.maximum;
       s->world.party.champions[h].mana.current=s->world.party.champions[h].mana.maximum;
      }
      M11_GameView_Draw(s,fb,320,200);
      int door133Click=(*door133&7)==4&&s->world.things->doors[133].button==1&&dm1heal_click(s,fb,167,81);
      for(int wait=0;door133Click&&wait<64&&(*door133&7);wait++)
       if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)break;
      int gemChestAction=-1,chestApproachAction=-1,pitApproachAction=-1;
      int terrainChestAction=-1,terrainChestApproachAction=-1,terrainPitApproachAction=-1;
      int gemChest=dm1fd_plan_square(s,map,28,0,&gemChestAction,0);
      int chestApproach=dm1fd_plan_square(s,map,27,0,&chestApproachAction,0);
      int pitApproach=dm1fd_plan_square(s,map,10,7,&pitApproachAction,0);
      int terrainChest=dm1fd_plan_square(s,map,28,0,&terrainChestAction,1);
      int terrainChestApproach=dm1fd_plan_square(s,map,27,0,&terrainChestApproachAction,1);
      int terrainPitApproach=dm1fd_plan_square(s,map,10,7,&terrainPitApproachAction,1);
      fprintf(stderr,"Map8 GEM_ROUTE Door133 click%d state%d pose%d,%d,d%d chest28,0 live%d terrain%d chestApproach27,0 live%d terrain%d pitApproach10,7 live%d terrain%d\n",
       door133Click,*door133&7,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,gemChest,terrainChest,chestApproach,terrainChestApproach,pitApproach,terrainPitApproach);
      return 1;
     }
     if(getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEST_ROUTE")&&secondOpen&&(*door132&7)==0){
      int sensorAction=-1;
      int terrainToSensor=dm1fd_plan_square(s,map,9,10,&sensorAction,1);
      int liveToSensor=dm1fd_plan_square(s,map,9,10,&sensorAction,0);
      int walked=liveToSensor&&dm1fd_walk_to_square(s,map,9,10);
      int stepped=0;
      if(walked&&dm1cavern_face(s,2))
       stepped=M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED;
      for(int wait=0;stepped&&wait<4;wait++)
       if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)break;
      int chestAtPit=chain_has(s,map,9,7,0x2405u);
      fprintf(stderr,"Map8 after Door122/132 chest-route pose%d,%d,d%d terrainToSensor252=%d live=%d walked=%d stepped=%d sensor=%d pit28,0=%02x chest-at-pit=%d\n",
       s->world.party.mapX,s->world.party.mapY,s->world.party.direction,terrainToSensor,liveToSensor,walked,stepped,
       s->world.things->sensors[252].value,
       s->world.dungeon->tiles[map].squareData[28*s->world.dungeon->maps[map].height],
       chestAtPit);
      FD_REQUIRE(chestAtPit&&s->world.things->sensors[252].sensorType==0,
       "the original floor sensor deposits the unique chest above the lower pit");
      if(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=THING_NONE)
       FD_REQUIRE(dm1gem_store(s,fb),"ordinary inventory input frees the leader hand for the chest");
      FD_REQUIRE(dm1fd_walk_to_square(s,map,11,12)&&dm1cavern_face(s,0)&&
       M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED&&
       pose(s,7,3,5,0),"ordinary up stair returns to the original upper pit level");
      FD_REQUIRE(dm1fd_walk_to_square(s,7,1,2)&&dm1cavern_face(s,0),
       "ordinary movement reaches the upper pit above the chest");
      FD_REQUIRE(dm1cavern_wait_step_gate(s)&&
       M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED&&
       pose(s,map,9,7,0),"ordinary upper-pit fall lands on the original chest square");
      int chestPickup=0;
      for(int item=0;item<16&&!chestPickup;item++){
       M11_GameView_Draw(s,fb,320,200);
       FD_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM)!=M11_GAME_INPUT_IGNORED,
        "ordinary floor input removes the chest pile's visible top item");
       unsigned short held=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
       chestPickup=(held&0x3fffu)==0x2405u;
       if(!chestPickup)FD_REQUIRE(held!=THING_NONE&&dm1gem_store(s,fb),
        "ordinary inventory input stores an item above the chest");
      }
      FD_REQUIRE(chestPickup&&!chain_has(s,map,9,7,0x2405u)&&dm1cavern_owners(s,0x2405u)==1,
       "ordinary floor input picks up the unique original chest");
      if(s->inventoryPanelActive)
       FD_REQUIRE(dm1heal_close_inventory(s,fb,s->dm1InventoryChampionOrdinal-1),
        "ordinary input closes the prior inventory panel");
      if(s->world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]!=THING_NONE)
       FD_REQUIRE(dm1heal_open_inventory(s,fb,0)&&dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND)&&
        dm1gem_store(s,fb),"ordinary inventory input clears the chest action hand");
      FD_REQUIRE(dm1heal_open_inventory(s,fb,0)&&dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND)&&
       s->v1OpenChestSlotsValid&&(s->v1OpenChestThing&0x3fffu)==0x2405u,
       "ordinary inventory input places and opens the original chest");
      int gemSlot=-1;
      for(int n=0;n<8;n++)if((s->v1OpenChestSlots[n]&0x3fffu)==0x2848u)gemSlot=n;
      int gemX=0,gemY=0,gemW=0,gemH=0;
      FD_REQUIRE(gemSlot>=0&&M11_GameView_GetV1ChestSlotBoxZone(gemSlot,&gemX,&gemY,&gemW,&gemH)&&
       dm1heal_click(s,fb,gemX+gemW/2,33+gemY+gemH/2)&&dm1heal_close_inventory(s,fb,0)&&
       (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fffu)==0x2848u&&
       dm1cavern_owners(s,0x2848u)==1,"ordinary chest input extracts its unique Green Gem");
      FD_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_DROP_ITEM)!=M11_GAME_INPUT_IGNORED&&
       chain_has(s,map,9,7,0x2848u)&&s->world.things->sensors[253].sensorType==0,
       "ordinary floor drop activates the Green Gem sensor at the lower pit");
      unsigned char *door98=&s->world.dungeon->tiles[map].squareData[9*s->world.dungeon->maps[map].height+8];
      for(int wait=0;wait<64&&(*door98&7);wait++)
       FD_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s),
        "native Door98 timer advances with the party alive");
      FD_REQUIRE((*door98&7)==0&&M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM)!=M11_GAME_INPUT_IGNORED&&
       (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fffu)==0x2848u&&
       dm1fd_walk_to_square(s,map,9,9),"ordinary pickup retrieves the Gem and crosses open Door98");
      fprintf(stderr,"Map8 original upper-pit chest pickup succeeded; Door98 open pose%d,%d,d%d GT%u chestOwners%d gemOwners%d\n",
       s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,
       dm1cavern_owners(s,0x2405u),dm1cavern_owners(s,0x2848u));
      int action=-1,stairX=-1,stairY=-1;
      int stairReachable=dm1fd_plan_down_stair(s,map,9,&action,&stairX,&stairY,0);
      fprintf(stderr,"Map8 CHEST_ROUTE down stair reachable%d at%d,%d action%d party%d,%d,d%d\n",
       stairReachable,stairX,stairY,action,s->world.party.mapX,s->world.party.mapY,s->world.party.direction);
      if(stairReachable&&dm1_pc34_floor_descend_real(s,map)){
       int chestMap=-1,chestX=-1,chestY=-1;
       for(int mi=0;mi<s->world.dungeon->header.mapCount;mi++){
        for(int yy=0;yy<s->world.dungeon->maps[mi].height;yy++)
         for(int xx=0;xx<s->world.dungeon->maps[mi].width;xx++)
          if(chain_has(s,mi,xx,yy,0x2405u)){chestMap=mi;chestX=xx;chestY=yy;}
       }
       fprintf(stderr,"Map9 CHEST_ROUTE arrival%d,%d,d%d chest%04x map%d at%d,%d\n",
        s->world.party.mapX,s->world.party.mapY,s->world.party.direction,0x2405,chestMap,chestX,chestY);
       dm1fd_report_frontier(s,9);
      }
      FD_REQUIRE(stairReachable&&s->world.party.mapIndex==9,
       "ordinary map8 movement and the original down stair reach map9 without a pose override");
      if(getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEST_RETURN")){
       FD_REQUIRE(pose(s,9,12,0,2)&&
        (s->world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]&0x3fffu)==0x2405u&&
        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fffu)==0x2848u&&
        dm1cavern_owners(s,0x2405u)==1&&dm1cavern_owners(s,0x2848u)==1,
        "the isolated map9 landing retains the unique carried chest and Green Gem");
       FD_REQUIRE(dm1cavern_face(s,0),"ordinary turns face the reciprocal map9 stair");
       FD_REQUIRE(dm1cavern_wait_step_gate(s),"native movement cooldown expires before returning up the stair");
       uint32_t returnTick=s->world.gameTick;
       FD_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED&&
        pose(s,map,10,4,0)&&s->world.gameTick==returnTick+1,
        "ordinary north input crosses the map edge beside the reciprocal stair without a pose override");
       int liveToDoor=dm1fd_plan_square(s,map,9,9,NULL,0);
       int terrainToDoor=dm1fd_plan_square(s,map,9,9,NULL,1);
       if(!liveToDoor&&terrainToDoor&&
          getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEST_RETURN_VEXIRK73")){
        int vx=-1,vy=-1;
        unsigned mana=s->world.party.champions[0].mana.current;
        unsigned hp=s->world.things->groups[73].health[0];
        FD_REQUIRE(pose(s,map,10,4,0)&&
         locate_group(s,73,&vx,&vy,NULL)==map&&vx==7&&vy==4&&
         mana>=13&&dm1gem_store(s,fb)&&dm1gem_formation(s,fb)&&
         dm1cavern_face(s,3)&&dm1stairs_swap_champions(s,fb,0,1)&&
         s->world.party.champions[0].cell==0,
         "ordinary inventory and formation place the real caster in the Vexirk's cell lane");
        fprintf(stderr,"Map8 CHEST_RETURN_VEXIRK73 aim groupCells%02x count%d heroCells%u/%u/%u heroDirs%u/%u/%u partyDir%d GT%u\n",
         s->world.things->groups[73].cells,s->world.things->groups[73].count,
         s->world.party.champions[0].cell,s->world.party.champions[1].cell,
         s->world.party.champions[2].cell,s->world.party.champions[0].direction,
         s->world.party.champions[1].direction,s->world.party.champions[2].direction,
         s->world.party.direction,s->world.gameTick);
        int power=getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEST_RETURN_VEXIRK73_PAL")?4:
         getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEST_RETURN_VEXIRK73_ON")?2:
         getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEST_RETURN_VEXIRK73_UM")?1:0;
        FD_REQUIRE(power?dm1fd_fireball_power(s,fb,power):dm1stairs_fireball(s,fb,0),
         "ordinary west-facing paid Fireball targets the live Door98 Vexirk");
        for(int x=7;x<=10;x++){
         unsigned char tile=s->world.dungeon->tiles[map].squareData[
          x*s->world.dungeon->maps[map].height+4];
         fprintf(stderr,"Map8 CHEST_RETURN_VEXIRK73 lane%d,4 tile%02x element%d\n",
          x,tile,(tile>>5)&7);
        }
        for(int wait=0;wait<8&&dm1iron_party_alive(s)&&
            s->world.things->groups[73].health[0]==hp;wait++){
         int groupMap=locate_group(s,73,&vx,&vy,NULL);
         for(int slot=0;slot<PROJECTILE_LIST_CAPACITY;slot++){
          const struct ProjectileInstance_Compat *p=&s->world.projectiles.entries[slot];
          if(p->reserved3&&p->mapIndex==map)
           fprintf(stderr,"Map8 CHEST_RETURN_VEXIRK73 wait%d C14slot%d subtype%d owner%d/%d at%d,%d cell%d dir%d KE%d GT%u\n",
            wait,slot,p->projectileSubtype,p->ownerKind,p->ownerIndex,
            p->mapX,p->mapY,p->cell,p->direction,p->kineticEnergy,s->world.gameTick);
         }
         fprintf(stderr,"Map8 CHEST_RETURN_VEXIRK73 wait%d groupMap%d at%d,%d HP%u partyHP%u/%u/%u GT%u\n",
          wait,groupMap,vx,vy,s->world.things->groups[73].health[0],
          s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,
          s->world.party.champions[2].hp.current,s->world.gameTick);
         (void)M11_GameView_AdvanceIdleTick(s);
        }
        fprintf(stderr,"Map8 CHEST_RETURN_VEXIRK73 fire HP%u->%u mana%u->%u pose%d,%d,d%d GT%u partyHP%u/%u/%u\n",
         hp,s->world.things->groups[73].health[0],mana,
         s->world.party.champions[0].mana.current,
         s->world.party.mapX,s->world.party.mapY,s->world.party.direction,
         s->world.gameTick,s->world.party.champions[0].hp.current,
         s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
        FD_REQUIRE(s->world.things->groups[73].health[0]<hp&&
         dm1iron_party_alive(s)&&dm1cavern_owners(s,0x2405u)==1&&
         dm1cavern_owners(s,0x2848u)==1,
         "source-paid Fireball hits the actual Door98 Vexirk with party and originals alive");
        if(getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEST_RETURN_VEXIRK73_STAIRS")){
         for(int drain=0;drain<8&&
             s->dm1V1MovementPipeline.commandQueue.count;drain++)
          (void)M11_GameView_PollDm1SourceCommands(s);
         uint32_t retreatTick=s->world.gameTick;
         int retreat=M11_GameView_HandleInput(s,M12_MENU_INPUT_STRAFE_LEFT);
         fprintf(stderr,"Map8 CHEST_RETURN_VEXIRK73 stairRetreat input%d pose%d:%d,%d,d%d GT%u->%u HP%u/%u/%u group73HP%u queue%d\n",
          retreat,s->world.party.mapIndex,s->world.party.mapX,
          s->world.party.mapY,s->world.party.direction,
          retreatTick,s->world.gameTick,
          s->world.party.champions[0].hp.current,
          s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,
          s->world.things->groups[73].health[0],
          s->dm1V1MovementPipeline.commandQueue.count);
         FD_REQUIRE(retreat!=M11_GAME_INPUT_IGNORED&&
          s->world.party.mapIndex==9&&dm1iron_party_alive(s)&&
          s->world.things->groups[73].health[0]>0&&
          dm1cavern_owners(s,0x2405u)==1&&dm1cavern_owners(s,0x2848u)==1,
          "ordinary stair input leaves the damaged Vexirk's missile lane before its next cast");
         if(getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEST_RETURN_VEXIRK73_STAIRS_FINISH")){
          unsigned hp0=s->world.party.champions[0].hp.current;
          unsigned hp1=s->world.party.champions[1].hp.current;
          unsigned hp2=s->world.party.champions[2].hp.current;
          int waited=0;
          for(;waited<64&&s->actionDisabledTicks[0]&&dm1iron_party_alive(s);waited++)
           (void)M11_GameView_AdvanceIdleTick(s);
          fprintf(stderr,"Map9 CHEST_RETURN_VEXIRK73 refuge waited%d cooldown%d GT%u HP%u/%u/%u mana%u carrierHP%u\n",
           waited,s->actionDisabledTicks[0],s->world.gameTick,
           s->world.party.champions[0].hp.current,
           s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,
           s->world.party.champions[0].mana.current,s->world.things->groups[73].health[0]);
          FD_REQUIRE(!s->actionDisabledTicks[0]&&pose(s,9,12,0,2)&&
           s->world.party.champions[0].hp.current>=hp0&&
           s->world.party.champions[1].hp.current>=hp1&&
           s->world.party.champions[2].hp.current>=hp2&&
           s->world.things->groups[73].health[0]==29,
           "ordinary time in original map9 stair refuge clears the real caster cooldown");
          FD_REQUIRE(dm1cavern_face(s,0)&&dm1cavern_wait_step_gate(s)&&
           M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED&&
           pose(s,map,10,4,0)&&dm1iron_party_alive(s),
           "ordinary reciprocal stair input returns to the original Door98 side");
          FD_REQUIRE(dm1gem_formation(s,fb)&&dm1cavern_face(s,3)&&
           (s->world.party.champions[0].cell==0||
            dm1stairs_swap_champions(s,fb,0,1))&&
           s->world.party.champions[0].cell==0&&
           locate_group(s,73,&vx,&vy,NULL)==map&&vx==7&&vy==4&&
           s->world.party.champions[0].mana.current>=13,
           "ordinary formation aligns a paid Lo Ful Ir with the wounded original Vexirk");
          unsigned lastHp=s->world.things->groups[73].health[0];
          FD_REQUIRE(dm1stairs_fireball(s,fb,0),
           "ordinary Lo Ful Ir fires from the source-aligned cell after stair refuge");
          for(int wait=0;wait<8&&dm1iron_party_alive(s)&&
              s->world.things->groups[73].health[0]==lastHp;wait++)
           (void)M11_GameView_AdvanceIdleTick(s);
          fprintf(stderr,"Map8 CHEST_RETURN_VEXIRK73 finishFire HP%u->%u GT%u partyHP%u/%u/%u queue%d\n",
           lastHp,s->world.things->groups[73].health[0],s->world.gameTick,
           s->world.party.champions[0].hp.current,
           s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,
           s->dm1V1MovementPipeline.commandQueue.count);
          FD_REQUIRE(lastHp==29&&s->world.things->groups[73].health[0]==0&&
           dm1iron_party_alive(s)&&locate_group(s,73,NULL,NULL,NULL)<0,
           "second source-paid ranged hit retires the original Door98 Vexirk");
          for(int drain=0;drain<8&&
              s->dm1V1MovementPipeline.commandQueue.count;drain++)
           (void)M11_GameView_PollDm1SourceCommands(s);
          uint32_t finishTick=s->world.gameTick;
          int finishRetreat=M11_GameView_HandleInput(s,M12_MENU_INPUT_STRAFE_LEFT);
          fprintf(stderr,"Map8 CHEST_RETURN_VEXIRK73 finishRetreat input%d pose%d:%d,%d,d%d GT%u->%u HP%u/%u/%u\n",
           finishRetreat,s->world.party.mapIndex,s->world.party.mapX,
           s->world.party.mapY,s->world.party.direction,finishTick,s->world.gameTick,
           s->world.party.champions[0].hp.current,
           s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
          FD_REQUIRE(finishRetreat!=M11_GAME_INPUT_IGNORED&&
           s->world.party.mapIndex==9&&dm1iron_party_alive(s)&&
           dm1cavern_owners(s,0x2405u)==1&&dm1cavern_owners(s,0x2848u)==1,
           "ordinary second stair retreat avoids the retired Vexirk's still airborne missiles");
          if(getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEST_RETURN_EARLY")){
           for(int wait=0;wait<10&&dm1iron_party_alive(s);wait++)
            (void)M11_GameView_AdvanceIdleTick(s);
           FD_REQUIRE(dm1iron_party_alive(s)&&dm1cavern_face(s,0)&&
            dm1cavern_wait_step_gate(s)&&
            M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED&&
            pose(s,map,10,4,0)&&dm1iron_party_alive(s),
            "ordinary waiting and reciprocal stair input return after Vexirk73 retires");
           int gx=-1,gy=-1;
           int group71Map=locate_group(s,71,&gx,&gy,NULL);
           fprintf(stderr,"Map8 CHEST_RETURN_EARLY reentry GT%u HP%u/%u/%u group71map%d at%d,%d liveDoor%d\n",
            s->world.gameTick,s->world.party.champions[0].hp.current,
            s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,
            group71Map,gx,gy,
            dm1fd_plan_square(s,map,9,9,NULL,0));
           liveToDoor=dm1fd_plan_square(s,map,9,9,NULL,0);
          }else return 1;
         }
         else return 1;
        }
        else return 1;
       }
       int reachedDoor=liveToDoor&&dm1fd_walk_to_square(s,map,9,9);
       fprintf(stderr,"Map8 CHEST_RETURN Door98 route live%d terrain%d walked%d pose%d,%d,d%d GT%u HP%u/%u/%u\n",
        liveToDoor,terrainToDoor,reachedDoor,s->world.party.mapX,s->world.party.mapY,
        s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,
        s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
       int carriedGem=0;
       for(int hero=0;hero<s->world.party.championCount;hero++)
        for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++)
         carriedGem+=(s->world.party.champions[hero].inventory[slot]&0x3fffu)==0x2848u;
       FD_REQUIRE(reachedDoor&&(*door98&7)==0&&
        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE?
         carriedGem==1:dm1gem_store(s,fb))&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
        (s->world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]&0x3fffu)==0x2405u&&
        dm1cavern_owners(s,0x2405u)==1&&dm1cavern_owners(s,0x2848u)==1,
        "ordinary return across Door98 stows the Gem and preserves both unique originals");
       fprintf(stderr,"Map8 CHEST_RETURN complete at9,9 GT%u chestOwners%d gemOwners%d\n",
        s->world.gameTick,dm1cavern_owners(s,0x2405u),dm1cavern_owners(s,0x2848u));
       if(getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEST_PLATES_ENTRY")){
        int plateLive=dm1fd_plan_square(s,map,16,3,NULL,0);
        int plateTerrain=dm1fd_plan_square(s,map,16,3,NULL,1);
        int plateWalked=plateLive&&dm1fd_walk_to_square(s,map,16,3);
        fprintf(stderr,"Map8 CHEST_PLATES_ENTRY live%d terrain%d walked%d pose%d,%d,d%d GT%u HP%u/%u/%u\n",
         plateLive,plateTerrain,plateWalked,s->world.party.mapX,s->world.party.mapY,
         s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,
         s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
        int gemCarried=0;
        for(int hero=0;hero<s->world.party.championCount;hero++)
         for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++)
          gemCarried+=(s->world.party.champions[hero].inventory[slot]&0x3fffu)==0x2848u;
        FD_REQUIRE(plateWalked&&dm1cavern_face(s,1)&&pose(s,map,16,3,1)&&
         (*door98&7)==0&&
         (s->world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]&0x3fffu)==0x2405u&&
         gemCarried==1&&dm1cavern_owners(s,0x2405u)==1&&dm1cavern_owners(s,0x2848u)==1,
         "ordinary map8 movement reaches the original six-plate entry carrying chest and Green Gem");
        fprintf(stderr,"Map8 CHEST_PLATES_ENTRY complete at16,3,E GT%u chestOwners%d gemOwners%d\n",
         s->world.gameTick,dm1cavern_owners(s,0x2405u),dm1cavern_owners(s,0x2848u));
        if(getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEST_FIRST_PLATE")){
         static const unsigned short candidates[]={
          0x2802u,0x1827u,0x287bu,0x1810u,0x1441u,0x5455u,
          0x6802u,0x6405u,0x688eu,0x5827u,0x687bu,0x144au};
         unsigned short weight=THING_NONE;
         for(size_t n=0;n<sizeof(candidates)/sizeof(candidates[0])&&weight==THING_NONE;n++)
          for(int hero=0;hero<s->world.party.championCount&&weight==THING_NONE;hero++)
           for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++)
            if((s->world.party.champions[hero].inventory[slot]&0x3fffu)==candidates[n]&&
               dm1cavern_owners(s,candidates[n])==1){weight=candidates[n];break;}
         fprintf(stderr,"Map8 CHEST_FIRST_PLATE carried weight%04x pose%d,%d,d%d GT%u\n",
          weight,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);
         FD_REQUIRE(weight!=THING_NONE&&dm1fd_walk_to_square(s,map,17,3)&&
          dm1cavern_face(s,1)&&dm1cavern_wait_step_gate(s)&&
          dm1gem_retrieve(s,fb,weight),
          "ordinary movement and inventory input prepare one original carried plate weight");
         int frontX=-1,frontY=-1,frontElement=-1,frontItems=-1,frontSummary=-1;
         FD_REQUIRE(M11_GameView_ProbeViewportFloorItemCounts(s,1,0,&frontX,&frontY,
          &frontElement,&frontItems,&frontSummary)&&frontX==18&&frontY==3&&frontItems==0&&
          s->world.things->sensors[261].sensorType==1&&
          s->world.things->sensors[261].effect==DM1_EFFECT_SET&&
          s->world.things->sensors[261].targetMapX==22&&
          s->world.things->sensors[261].targetMapY==3&&
          s->world.things->sensors[261].targetCell==3,
          "the first empty original plate owns the westbound source launcher SET");
         M11_GameView_Draw(s,fb,320,200);
         uint32_t dropTick=s->world.gameTick;
         FD_REQUIRE(dm1heal_click(s,fb,120,133)&&s->world.gameTick==dropTick+1&&
          DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
          chain_has(s,map,18,3,weight)&&dm1cavern_owners(s,weight)==1,
          "ordinary F0374 front-floor drop uniquely arms the first source plate");
         int escaped=M11_GameView_HandleInput(s,M12_MENU_INPUT_STRAFE_RIGHT)!=M11_GAME_INPUT_IGNORED;
         fprintf(stderr,"Map8 CHEST_FIRST_PLATE dropTick%u escape%d pose%d,%d,d%d GT%u HP%u/%u/%u\n",
          dropTick,escaped,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,
          s->world.gameTick,s->world.party.champions[0].hp.current,
          s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
         FD_REQUIRE(escaped&&pose(s,map,17,4,1)&&dm1iron_party_alive(s),
          "ordinary immediate south strafe leaves the first fireball row alive");
         int launched=0;
         for(int wait=0;wait<32&&!launched&&dm1iron_party_alive(s);wait++){
          for(int slot=0;slot<PROJECTILE_LIST_CAPACITY;slot++){
           const struct ProjectileInstance_Compat *p=&s->world.projectiles.entries[slot];
           launched|=p->reserved3&&p->projectileSubtype==PROJECTILE_SUBTYPE_FIREBALL&&
            p->launchedAtTick>=(int)dropTick;
          }
          if(!launched)FD_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED,
           "native first-plate launcher advances while the party stays off its row");
         }
         FD_REQUIRE(launched&&pose(s,map,17,4,1)&&dm1iron_party_alive(s)&&
          chain_has(s,map,18,3,weight)&&dm1cavern_owners(s,weight)==1&&
          dm1cavern_owners(s,0x2405u)==1&&dm1cavern_owners(s,0x2848u)==1,
          "the first original plate launches a real fireball while all unique owners and heroes survive");
         fprintf(stderr,"Map8 CHEST_FIRST_PLATE complete item%04x GT%u HP%u/%u/%u\n",
          weight,s->world.gameTick,s->world.party.champions[0].hp.current,
          s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
         if(getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEST_SECOND_PLATE")){
          int firstActive=1;
          for(int wait=0;wait<32&&firstActive;wait++){
           firstActive=0;
           for(int slot=0;slot<PROJECTILE_LIST_CAPACITY;slot++){
            const struct ProjectileInstance_Compat *p=&s->world.projectiles.entries[slot];
            firstActive|=p->reserved3&&p->projectileSubtype==PROJECTILE_SUBTYPE_FIREBALL&&
             p->launchedAtTick>=(int)dropTick;
           }
           if(firstActive)FD_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&
            pose(s,map,17,4,1)&&dm1iron_party_alive(s),
            "native first-row projectile retires while the party waits on the lower approach");
          }
          FD_REQUIRE(!firstActive&&pose(s,map,17,4,1),
           "first-row projectile retires before crossing into its former lane");
          unsigned short secondWeight=THING_NONE;
          for(size_t n=0;n<sizeof(candidates)/sizeof(candidates[0])&&secondWeight==THING_NONE;n++)
           for(int hero=0;hero<s->world.party.championCount&&secondWeight==THING_NONE;hero++)
            for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++)
             if(candidates[n]!=weight&&
                (s->world.party.champions[hero].inventory[slot]&0x3fffu)==candidates[n]&&
                dm1cavern_owners(s,candidates[n])==1){secondWeight=candidates[n];break;}
          int frontX=-1,frontY=-1,frontElement=-1,frontItems=-1,frontSummary=-1;
          FD_REQUIRE(secondWeight!=THING_NONE&&
           M11_GameView_ProbeViewportFloorItemCounts(s,1,0,&frontX,&frontY,
            &frontElement,&frontItems,&frontSummary)&&frontX==18&&frontY==4&&frontItems==0&&
           s->world.things->sensors[258].sensorType==1&&
           s->world.things->sensors[258].effect==DM1_EFFECT_SET&&
           s->world.things->sensors[258].targetMapX==22&&
           s->world.things->sensors[258].targetMapY==4&&
           s->world.things->sensors[258].targetCell==3&&
           s->world.things->sensors[257].sensorType==8,
           "the empty lower plate owns its original SET and fireball launcher");
          FD_REQUIRE(dm1gem_retrieve(s,fb,secondWeight)&&
           (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fffu)==secondWeight,
           "ordinary inventory input retrieves a distinct original carried weight");
          M11_GameView_Draw(s,fb,320,200);
          uint32_t secondDropTick=s->world.gameTick;
          FD_REQUIRE(dm1heal_click(s,fb,120,133)&&s->world.gameTick==secondDropTick+1&&
           DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
           chain_has(s,map,18,4,secondWeight)&&dm1cavern_owners(s,secondWeight)==1,
           "ordinary F0374 drop arms the distinct lower source plate");
          int escapedNorth=M11_GameView_HandleInput(s,M12_MENU_INPUT_STRAFE_LEFT)!=M11_GAME_INPUT_IGNORED;
          fprintf(stderr,"Map8 CHEST_SECOND_PLATE weight%04x dropTick%u escape%d pose%d,%d,d%d GT%u HP%u/%u/%u\n",
           secondWeight,secondDropTick,escapedNorth,s->world.party.mapX,s->world.party.mapY,
           s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,
           s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
          FD_REQUIRE(escapedNorth&&pose(s,map,17,3,1)&&dm1iron_party_alive(s),
           "ordinary immediate north strafe leaves the lower fireball row alive");
          int secondLaunched=0;
          for(int wait=0;wait<32&&!secondLaunched&&dm1iron_party_alive(s);wait++){
           for(int slot=0;slot<PROJECTILE_LIST_CAPACITY;slot++){
            const struct ProjectileInstance_Compat *p=&s->world.projectiles.entries[slot];
            secondLaunched|=p->reserved3&&p->projectileSubtype==PROJECTILE_SUBTYPE_FIREBALL&&
             p->launchedAtTick>=(int)secondDropTick&&p->mapY==4;
           }
           if(!secondLaunched)FD_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED,
            "native lower-plate launcher advances while the party stays off its row");
          }
          FD_REQUIRE(secondLaunched&&pose(s,map,17,3,1)&&dm1iron_party_alive(s)&&
           chain_has(s,map,18,3,weight)&&chain_has(s,map,18,4,secondWeight)&&
           dm1cavern_owners(s,weight)==1&&dm1cavern_owners(s,secondWeight)==1&&
           dm1cavern_owners(s,0x2405u)==1&&dm1cavern_owners(s,0x2848u)==1,
           "the second original plate launches its lower-row fireball with unique owners alive");
          fprintf(stderr,"Map8 CHEST_SECOND_PLATE complete GT%u HP%u/%u/%u\n",
           s->world.gameTick,s->world.party.champions[0].hp.current,
           s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
          if(getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEST_THIRD_PLATE")){
           int lanesBusy=1;
           for(int wait=0;wait<32&&lanesBusy;wait++){
            lanesBusy=0;
            for(int slot=0;slot<PROJECTILE_LIST_CAPACITY;slot++){
             const struct ProjectileInstance_Compat *p=&s->world.projectiles.entries[slot];
             lanesBusy|=p->reserved3&&p->projectileSubtype==PROJECTILE_SUBTYPE_FIREBALL&&
              p->mapIndex==map&&(p->mapY==3||p->mapY==4);
            }
            for(int row=0;row<dm1wt_event_rows(s);row++){
             struct TimelineEvent_Compat e;
             if(!dm1wt_event_at(s,row,&e)||e.mapIndex!=map)continue;
             lanesBusy|=e.kind==TIMELINE_EVENT_SQUARE_STATE&&e.mapX==22&&
              (e.mapY==3||e.mapY==4);
             lanesBusy|=e.kind==TIMELINE_EVENT_PROJECTILE_MOVE&&
              (e.mapY==3||e.mapY==4);
            }
            if(lanesBusy)FD_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&
             pose(s,map,17,3,1)&&dm1iron_party_alive(s),
             "native launcher and projectile events retire before the third plate approach");
           }
           FD_REQUIRE(!lanesBusy&&pose(s,map,17,3,1),
            "both original firing rows are quiet before crossing the first plate");
           unsigned short thirdWeight=THING_NONE;
           for(size_t n=0;n<sizeof(candidates)/sizeof(candidates[0])&&thirdWeight==THING_NONE;n++)
            for(int hero=0;hero<s->world.party.championCount&&thirdWeight==THING_NONE;hero++)
             for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++)
              if(candidates[n]!=weight&&candidates[n]!=secondWeight&&
                 (s->world.party.champions[hero].inventory[slot]&0x3fffu)==candidates[n]&&
                 dm1cavern_owners(s,candidates[n])==1){thirdWeight=candidates[n];break;}
           FD_REQUIRE(thirdWeight!=THING_NONE&&
            M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED&&
            pose(s,map,18,3,1)&&dm1iron_party_alive(s),
            "ordinary east step reaches the first occupied plate with a third original weight");
           int frontX=-1,frontY=-1,frontElement=-1,frontItems=-1,frontSummary=-1;
           FD_REQUIRE(M11_GameView_ProbeViewportFloorItemCounts(s,1,0,&frontX,&frontY,
             &frontElement,&frontItems,&frontSummary)&&frontX==19&&frontY==3&&frontItems==0&&
            s->world.things->sensors[262].sensorType==1&&
            s->world.things->sensors[262].effect==DM1_EFFECT_SET&&
            s->world.things->sensors[262].targetMapX==22&&
            s->world.things->sensors[262].targetMapY==3&&
            s->world.things->sensors[262].targetCell==3&&
            s->world.things->sensors[256].sensorType==8,
            "the empty third upper plate owns its original SET and fireball launcher");
           FD_REQUIRE(dm1gem_retrieve(s,fb,thirdWeight)&&
            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fffu)==thirdWeight,
            "ordinary inventory input retrieves the distinct third original weight");
           M11_GameView_Draw(s,fb,320,200);
           uint32_t thirdDropTick=s->world.gameTick;
           FD_REQUIRE(dm1heal_click(s,fb,120,133)&&s->world.gameTick==thirdDropTick+1&&
            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
            chain_has(s,map,19,3,thirdWeight)&&dm1cavern_owners(s,thirdWeight)==1,
            "ordinary F0374 drop arms the third upper source plate");
           int escapedSouth=M11_GameView_HandleInput(s,M12_MENU_INPUT_STRAFE_RIGHT)!=M11_GAME_INPUT_IGNORED;
           fprintf(stderr,"Map8 CHEST_THIRD_PLATE weight%04x dropTick%u escape%d pose%d,%d,d%d GT%u HP%u/%u/%u\n",
            thirdWeight,thirdDropTick,escapedSouth,s->world.party.mapX,s->world.party.mapY,
            s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,
            s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
           FD_REQUIRE(escapedSouth&&pose(s,map,18,4,1)&&dm1iron_party_alive(s),
            "ordinary immediate south strafe leaves the third fireball row alive");
           int thirdLaunched=0;
           for(int wait=0;wait<32&&!thirdLaunched&&dm1iron_party_alive(s);wait++){
            for(int slot=0;slot<PROJECTILE_LIST_CAPACITY;slot++){
             const struct ProjectileInstance_Compat *p=&s->world.projectiles.entries[slot];
             thirdLaunched|=p->reserved3&&p->projectileSubtype==PROJECTILE_SUBTYPE_FIREBALL&&
              p->launchedAtTick>=(int)thirdDropTick&&p->mapY==3;
            }
            if(!thirdLaunched)FD_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED,
             "native third-plate launcher advances while the party stays off its row");
           }
           FD_REQUIRE(thirdLaunched&&pose(s,map,18,4,1)&&dm1iron_party_alive(s)&&
            chain_has(s,map,18,3,weight)&&chain_has(s,map,18,4,secondWeight)&&
            chain_has(s,map,19,3,thirdWeight)&&
            dm1cavern_owners(s,weight)==1&&dm1cavern_owners(s,secondWeight)==1&&
            dm1cavern_owners(s,thirdWeight)==1&&
            dm1cavern_owners(s,0x2405u)==1&&dm1cavern_owners(s,0x2848u)==1,
            "the third original plate launches its upper-row fireball with unique owners alive");
           fprintf(stderr,"Map8 CHEST_THIRD_PLATE complete GT%u HP%u/%u/%u\n",
            s->world.gameTick,s->world.party.champions[0].hp.current,
            s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
           if(getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEST_FOURTH_PLATE")){
            int lanesBusy=1;
            for(int wait=0;wait<32&&lanesBusy;wait++){
             lanesBusy=0;
             for(int slot=0;slot<PROJECTILE_LIST_CAPACITY;slot++){
              const struct ProjectileInstance_Compat *p=&s->world.projectiles.entries[slot];
              lanesBusy|=p->reserved3&&p->projectileSubtype==PROJECTILE_SUBTYPE_FIREBALL&&
               p->mapIndex==map&&(p->mapY==3||p->mapY==4);
             }
             for(int row=0;row<dm1wt_event_rows(s);row++){
              struct TimelineEvent_Compat e;
              if(!dm1wt_event_at(s,row,&e)||e.mapIndex!=map)continue;
              lanesBusy|=e.kind==TIMELINE_EVENT_SQUARE_STATE&&e.mapX==22&&
               (e.mapY==3||e.mapY==4);
              lanesBusy|=e.kind==TIMELINE_EVENT_PROJECTILE_MOVE&&
               (e.mapY==3||e.mapY==4);
             }
             if(lanesBusy)FD_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&
              pose(s,map,18,4,1)&&dm1iron_party_alive(s),
              "native upper and lower fireball events retire before the fourth plate");
            }
            FD_REQUIRE(!lanesBusy&&pose(s,map,18,4,1),
             "both firing rows are quiet before the fourth plate drop");
            unsigned short fourthWeight=THING_NONE;
            for(size_t n=0;n<sizeof(candidates)/sizeof(candidates[0])&&fourthWeight==THING_NONE;n++)
             for(int hero=0;hero<s->world.party.championCount&&fourthWeight==THING_NONE;hero++)
              for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++)
               if(candidates[n]!=weight&&candidates[n]!=secondWeight&&candidates[n]!=thirdWeight&&
                  (s->world.party.champions[hero].inventory[slot]&0x3fffu)==candidates[n]&&
                  dm1cavern_owners(s,candidates[n])==1){fourthWeight=candidates[n];break;}
            if(fourthWeight==THING_NONE){
             FD_REQUIRE(chain_has(s,map,18,4,secondWeight)&&
              M11_GameView_HandleInput(s,M12_MENU_INPUT_DOWN)!=M11_GAME_INPUT_IGNORED&&
              pose(s,map,17,4,1)&&dm1cavern_wait_step_gate(s),
              "ordinary west step exposes the original second weight for rendered floor pickup");
             M11_GameView_Draw(s,fb,320,200);
             M11_Dm1FloorItemHostPresentationReceipt pickup;
             M11_GameView_GetDm1FloorItemHostPresentationReceipt(&pickup);
             FD_REQUIRE(pickup.valid&&pickup.floorItemLane&&pickup.destinationW>0&&pickup.destinationH>0&&
              dm1heal_click(s,fb,pickup.destinationX+pickup.destinationW/2,
               pickup.destinationY+pickup.destinationH/2)&&
              (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fffu)==secondWeight&&
              !chain_has(s,map,18,4,secondWeight)&&dm1cavern_owners(s,secondWeight)==1,
              "ordinary rendered pickup transfers the second original weight to the leader hand");
             int pendingClear=0;
             for(int row=0;row<dm1wt_event_rows(s);row++){
              struct TimelineEvent_Compat e;
              pendingClear+=dm1wt_event_at(s,row,&e)&&e.kind==TIMELINE_EVENT_SQUARE_STATE&&
               e.mapIndex==map&&e.mapX==22&&e.mapY==4&&e.aux1==DM1_EFFECT_CLEAR;
             }
             FD_REQUIRE(!pendingClear&&s->world.things->sensors[258].sensorType==1&&
              s->world.things->sensors[258].effect==DM1_EFFECT_SET&&
              s->world.things->sensors[258].targetMapX==22&&
              s->world.things->sensors[258].targetMapY==4,
              "removing the non-HOLD second weight leaves its source SET without a queued CLEAR");
             FD_REQUIRE(dm1cavern_wait_step_gate(s)&&
              M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED&&
              pose(s,map,18,4,1)&&dm1iron_party_alive(s),
              "ordinary return to the lower approach keeps the reclaimed weight in hand");
             fourthWeight=secondWeight;
             fprintf(stderr,"Map8 CHEST_FOURTH_PLATE reused%04x pose%d,%d GT%u HP%u/%u/%u\n",
              fourthWeight,s->world.party.mapX,s->world.party.mapY,s->world.gameTick,
              s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,
              s->world.party.champions[2].hp.current);
            }
            int frontX=-1,frontY=-1,frontElement=-1,frontItems=-1,frontSummary=-1;
            int frontValid=M11_GameView_ProbeViewportFloorItemCounts(s,1,0,&frontX,&frontY,
              &frontElement,&frontItems,&frontSummary);
            FD_REQUIRE(fourthWeight!=THING_NONE&&
             frontValid&&frontX==19&&frontY==4&&frontItems==0&&
             s->world.things->sensors[259].sensorType==1&&
             s->world.things->sensors[259].effect==DM1_EFFECT_SET&&
             s->world.things->sensors[259].targetMapX==22&&
             s->world.things->sensors[259].targetMapY==4&&
             s->world.things->sensors[259].targetCell==3&&
             s->world.things->sensors[257].sensorType==8,
             "the empty fourth lower plate owns its original SET and fireball launcher");
            FD_REQUIRE((DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fffu)==fourthWeight||
             dm1gem_retrieve(s,fb,fourthWeight),
             "ordinary inventory or rendered floor input holds the fourth original weight");
            FD_REQUIRE(
             (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fffu)==fourthWeight,
             "ordinary input retains the fourth original weight in the leader hand");
            M11_GameView_Draw(s,fb,320,200);
            uint32_t fourthDropTick=s->world.gameTick;
            FD_REQUIRE(dm1heal_click(s,fb,120,133)&&s->world.gameTick==fourthDropTick+1&&
             DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
             chain_has(s,map,19,4,fourthWeight)&&dm1cavern_owners(s,fourthWeight)==1,
             "ordinary F0374 drop arms the fourth lower source plate");
            int escapedNorth=M11_GameView_HandleInput(s,M12_MENU_INPUT_STRAFE_LEFT)!=M11_GAME_INPUT_IGNORED;
            fprintf(stderr,"Map8 CHEST_FOURTH_PLATE weight%04x dropTick%u escape%d pose%d,%d,d%d GT%u HP%u/%u/%u\n",
             fourthWeight,fourthDropTick,escapedNorth,s->world.party.mapX,s->world.party.mapY,
             s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,
             s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
            FD_REQUIRE(escapedNorth&&pose(s,map,18,3,1)&&dm1iron_party_alive(s),
             "ordinary immediate north strafe leaves the fourth fireball row alive");
            int fourthLaunched=0;
            for(int wait=0;wait<32&&!fourthLaunched&&dm1iron_party_alive(s);wait++){
             for(int slot=0;slot<PROJECTILE_LIST_CAPACITY;slot++){
              const struct ProjectileInstance_Compat *p=&s->world.projectiles.entries[slot];
              fourthLaunched|=p->reserved3&&p->projectileSubtype==PROJECTILE_SUBTYPE_FIREBALL&&
               p->launchedAtTick>=(int)fourthDropTick&&p->mapY==4;
             }
             if(!fourthLaunched)FD_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED,
              "native fourth-plate launcher advances while the party stays off its row");
            }
            FD_REQUIRE(fourthLaunched&&pose(s,map,18,3,1)&&dm1iron_party_alive(s)&&
             chain_has(s,map,18,3,weight)&&chain_has(s,map,19,3,thirdWeight)&&
             chain_has(s,map,19,4,fourthWeight)&&
             dm1cavern_owners(s,weight)==1&&dm1cavern_owners(s,secondWeight)==1&&
             dm1cavern_owners(s,thirdWeight)==1&&dm1cavern_owners(s,fourthWeight)==1&&
             dm1cavern_owners(s,0x2405u)==1&&dm1cavern_owners(s,0x2848u)==1,
             "the fourth original plate launches its lower-row fireball with unique owners alive");
            fprintf(stderr,"Map8 CHEST_FOURTH_PLATE complete GT%u HP%u/%u/%u\n",
             s->world.gameTick,s->world.party.champions[0].hp.current,
             s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
            if(getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEST_FIFTH_PLATE")){
             int lanesBusy=1;
             for(int wait=0;wait<32&&lanesBusy;wait++){
              lanesBusy=0;
              for(int slot=0;slot<PROJECTILE_LIST_CAPACITY;slot++){
               const struct ProjectileInstance_Compat *p=&s->world.projectiles.entries[slot];
               lanesBusy|=p->reserved3&&p->projectileSubtype==PROJECTILE_SUBTYPE_FIREBALL&&
                p->mapIndex==map&&(p->mapY==3||p->mapY==4);
              }
              for(int row=0;row<dm1wt_event_rows(s);row++){
               struct TimelineEvent_Compat e;
               if(!dm1wt_event_at(s,row,&e)||e.mapIndex!=map)continue;
               lanesBusy|=e.kind==TIMELINE_EVENT_SQUARE_STATE&&e.mapX==22&&
                (e.mapY==3||e.mapY==4);
               lanesBusy|=e.kind==TIMELINE_EVENT_PROJECTILE_MOVE&&
                (e.mapY==3||e.mapY==4);
              }
              if(lanesBusy)FD_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&
               pose(s,map,18,3,1)&&dm1iron_party_alive(s),
               "both native fireball rows retire before fifth-plate retrieval");
             }
             FD_REQUIRE(!lanesBusy&&pose(s,map,18,3,1)&&
              chain_has(s,map,19,3,thirdWeight),
              "the original third weight remains directly ahead after both rows clear");
             M11_GameView_Draw(s,fb,320,200);
             M11_Dm1FloorItemHostPresentationReceipt pickup;
             M11_GameView_GetDm1FloorItemHostPresentationReceipt(&pickup);
             FD_REQUIRE(pickup.valid&&pickup.floorItemLane&&pickup.destinationW>0&&pickup.destinationH>0&&
              dm1heal_click(s,fb,pickup.destinationX+pickup.destinationW/2,
               pickup.destinationY+pickup.destinationH/2)&&
              (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fffu)==thirdWeight&&
              !chain_has(s,map,19,3,thirdWeight)&&dm1cavern_owners(s,thirdWeight)==1,
              "ordinary rendered pickup transfers the third original weight to the leader hand");
             int pendingClear=0;
             for(int row=0;row<dm1wt_event_rows(s);row++){
              struct TimelineEvent_Compat e;
              pendingClear+=dm1wt_event_at(s,row,&e)&&e.kind==TIMELINE_EVENT_SQUARE_STATE&&
               e.mapIndex==map&&e.mapX==22&&e.mapY==3&&e.aux1==DM1_EFFECT_CLEAR;
             }
             FD_REQUIRE(!pendingClear&&s->world.things->sensors[262].sensorType==1&&
              s->world.things->sensors[262].effect==DM1_EFFECT_SET&&
              s->world.things->sensors[262].targetMapX==22&&
              s->world.things->sensors[262].targetMapY==3&&
              dm1cavern_wait_step_gate(s),
              "non-HOLD third-plate removal leaves its source SET and clears the movement gate");
             FD_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED&&
              pose(s,map,19,3,1)&&dm1iron_party_alive(s),
              "ordinary east step reaches the empty former third plate holding its original weight");
             int frontX=-1,frontY=-1,frontElement=-1,frontItems=-1,frontSummary=-1;
             FD_REQUIRE(M11_GameView_ProbeViewportFloorItemCounts(s,1,0,&frontX,&frontY,
               &frontElement,&frontItems,&frontSummary)&&frontX==20&&frontY==3&&frontItems==0&&
              s->world.things->sensors[263].sensorType==1&&
              s->world.things->sensors[263].effect==DM1_EFFECT_SET&&
              s->world.things->sensors[263].targetMapX==22&&
              s->world.things->sensors[263].targetMapY==3&&
              s->world.things->sensors[263].targetCell==3&&
              s->world.things->sensors[256].sensorType==8,
              "the empty fifth upper plate owns its original SET and fireball launcher");
             M11_GameView_Draw(s,fb,320,200);
             uint32_t fifthDropTick=s->world.gameTick;
             FD_REQUIRE(dm1heal_click(s,fb,120,133)&&s->world.gameTick==fifthDropTick+1&&
              DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
              chain_has(s,map,20,3,thirdWeight)&&dm1cavern_owners(s,thirdWeight)==1,
              "ordinary immediate F0374 drop moves the reclaimed weight onto fifth plate");
             int escapedSouth=M11_GameView_HandleInput(s,M12_MENU_INPUT_STRAFE_RIGHT)!=M11_GAME_INPUT_IGNORED;
             fprintf(stderr,"Map8 CHEST_FIFTH_PLATE weight%04x dropTick%u escape%d pose%d,%d,d%d GT%u HP%u/%u/%u\n",
              thirdWeight,fifthDropTick,escapedSouth,s->world.party.mapX,s->world.party.mapY,
              s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,
              s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
             FD_REQUIRE(escapedSouth&&pose(s,map,19,4,1)&&dm1iron_party_alive(s),
              "ordinary immediate south strafe leaves the fifth fireball row alive");
             int fifthLaunched=0;
             for(int wait=0;wait<32&&!fifthLaunched&&dm1iron_party_alive(s);wait++){
              for(int slot=0;slot<PROJECTILE_LIST_CAPACITY;slot++){
               const struct ProjectileInstance_Compat *p=&s->world.projectiles.entries[slot];
               fifthLaunched|=p->reserved3&&p->projectileSubtype==PROJECTILE_SUBTYPE_FIREBALL&&
                p->launchedAtTick>=(int)fifthDropTick&&p->mapY==3;
              }
              if(!fifthLaunched)FD_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED,
               "native fifth-plate launcher advances while the party stays off its row");
             }
             FD_REQUIRE(fifthLaunched&&pose(s,map,19,4,1)&&dm1iron_party_alive(s)&&
              chain_has(s,map,18,3,weight)&&chain_has(s,map,19,4,secondWeight)&&
              chain_has(s,map,20,3,thirdWeight)&&
              dm1cavern_owners(s,weight)==1&&dm1cavern_owners(s,secondWeight)==1&&
              dm1cavern_owners(s,thirdWeight)==1&&
              dm1cavern_owners(s,0x2405u)==1&&dm1cavern_owners(s,0x2848u)==1,
              "the fifth original plate launches its upper-row fireball with unique owners alive");
             fprintf(stderr,"Map8 CHEST_FIFTH_PLATE complete GT%u HP%u/%u/%u\n",
              s->world.gameTick,s->world.party.champions[0].hp.current,
              s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
             if(getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEST_SIXTH_PLATE")){
              int lanesBusy=1;
              for(int wait=0;wait<32&&lanesBusy;wait++){
               lanesBusy=0;
               for(int slot=0;slot<PROJECTILE_LIST_CAPACITY;slot++){
                const struct ProjectileInstance_Compat *p=&s->world.projectiles.entries[slot];
                lanesBusy|=p->reserved3&&p->projectileSubtype==PROJECTILE_SUBTYPE_FIREBALL&&
                 p->mapIndex==map&&(p->mapY==3||p->mapY==4);
               }
               for(int row=0;row<dm1wt_event_rows(s);row++){
                struct TimelineEvent_Compat e;
                if(!dm1wt_event_at(s,row,&e)||e.mapIndex!=map)continue;
                lanesBusy|=e.kind==TIMELINE_EVENT_SQUARE_STATE&&e.mapX==22&&
                 (e.mapY==3||e.mapY==4);
                lanesBusy|=e.kind==TIMELINE_EVENT_PROJECTILE_MOVE&&
                 (e.mapY==3||e.mapY==4);
               }
               if(lanesBusy)FD_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&
                pose(s,map,19,4,1)&&dm1iron_party_alive(s),
                "both native fireball rows retire before sixth-plate retrieval");
              }
              FD_REQUIRE(!lanesBusy&&chain_has(s,map,19,4,secondWeight)&&
               M11_GameView_HandleInput(s,M12_MENU_INPUT_DOWN)!=M11_GAME_INPUT_IGNORED&&
               pose(s,map,18,4,1)&&dm1cavern_wait_step_gate(s),
               "ordinary west step exposes the fourth-plate weight for rendered pickup");
              M11_GameView_Draw(s,fb,320,200);
              M11_Dm1FloorItemHostPresentationReceipt pickup;
              M11_GameView_GetDm1FloorItemHostPresentationReceipt(&pickup);
              FD_REQUIRE(pickup.valid&&pickup.floorItemLane&&pickup.destinationW>0&&pickup.destinationH>0&&
               dm1heal_click(s,fb,pickup.destinationX+pickup.destinationW/2,
                pickup.destinationY+pickup.destinationH/2)&&
               (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fffu)==secondWeight&&
               !chain_has(s,map,19,4,secondWeight)&&dm1cavern_owners(s,secondWeight)==1,
               "ordinary rendered pickup transfers the fourth-plate weight to the leader hand");
              int pendingClear=0;
              for(int row=0;row<dm1wt_event_rows(s);row++){
               struct TimelineEvent_Compat e;
               pendingClear+=dm1wt_event_at(s,row,&e)&&e.kind==TIMELINE_EVENT_SQUARE_STATE&&
                e.mapIndex==map&&e.mapX==22&&e.mapY==4&&e.aux1==DM1_EFFECT_CLEAR;
              }
              FD_REQUIRE(!pendingClear&&s->world.things->sensors[259].sensorType==1&&
               s->world.things->sensors[259].effect==DM1_EFFECT_SET&&
               s->world.things->sensors[259].targetMapX==22&&
               s->world.things->sensors[259].targetMapY==4&&dm1cavern_wait_step_gate(s),
               "non-HOLD fourth-plate removal leaves its source SET and clears movement gate");
              FD_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED&&
               pose(s,map,19,4,1)&&dm1iron_party_alive(s),
               "ordinary east step reaches the empty former fourth plate holding its weight");
              int frontX=-1,frontY=-1,frontElement=-1,frontItems=-1,frontSummary=-1;
              FD_REQUIRE(M11_GameView_ProbeViewportFloorItemCounts(s,1,0,&frontX,&frontY,
                &frontElement,&frontItems,&frontSummary)&&frontX==20&&frontY==4&&frontItems==0&&
               s->world.things->sensors[260].sensorType==1&&
               s->world.things->sensors[260].effect==DM1_EFFECT_SET&&
               s->world.things->sensors[260].targetMapX==22&&
               s->world.things->sensors[260].targetMapY==4&&
               s->world.things->sensors[260].targetCell==3&&
               s->world.things->sensors[257].sensorType==8,
               "the empty sixth lower plate owns its original SET and fireball launcher");
              M11_GameView_Draw(s,fb,320,200);
              uint32_t sixthDropTick=s->world.gameTick;
              FD_REQUIRE(dm1heal_click(s,fb,120,133)&&s->world.gameTick==sixthDropTick+1&&
               DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
               chain_has(s,map,20,4,secondWeight)&&dm1cavern_owners(s,secondWeight)==1,
               "ordinary immediate F0374 drop moves the reclaimed weight onto sixth plate");
              int escapedWest=M11_GameView_HandleInput(s,M12_MENU_INPUT_DOWN)!=M11_GAME_INPUT_IGNORED;
              int reachedWest=pose(s,map,18,4,1)&&dm1iron_party_alive(s);
              int escapedNorth=reachedWest&&
               M11_GameView_HandleInput(s,M12_MENU_INPUT_STRAFE_LEFT)!=M11_GAME_INPUT_IGNORED;
              for(int retry=0;retry<3&&escapedNorth&&!pose(s,map,18,3,1)&&
                  dm1iron_party_alive(s);retry++){
               (void)M11_GameView_AdvanceIdleTick(s);
               if(!pose(s,map,18,3,1))
                escapedNorth=M11_GameView_HandleInput(s,M12_MENU_INPUT_STRAFE_LEFT)!=M11_GAME_INPUT_IGNORED;
              }
              fprintf(stderr,"Map8 CHEST_SIXTH_PLATE weight%04x dropTick%u west%d north%d pose%d,%d,d%d GT%u HP%u/%u/%u\n",
               secondWeight,sixthDropTick,escapedWest,escapedNorth,s->world.party.mapX,s->world.party.mapY,
               s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,
               s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
              FD_REQUIRE(escapedWest&&escapedNorth&&pose(s,map,18,3,1)&&dm1iron_party_alive(s),
               "ordinary west and north escape leaves the sixth fireball row alive");
              int sixthLaunched=0;
              for(int wait=0;wait<32&&!sixthLaunched&&dm1iron_party_alive(s);wait++){
               for(int slot=0;slot<PROJECTILE_LIST_CAPACITY;slot++){
                const struct ProjectileInstance_Compat *p=&s->world.projectiles.entries[slot];
                sixthLaunched|=p->reserved3&&p->projectileSubtype==PROJECTILE_SUBTYPE_FIREBALL&&
                 p->launchedAtTick>=(int)sixthDropTick&&p->mapY==4;
               }
               if(!sixthLaunched)FD_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED,
                "native sixth-plate launcher advances while the party stays off its row");
              }
              FD_REQUIRE(sixthLaunched&&pose(s,map,18,3,1)&&dm1iron_party_alive(s)&&
               chain_has(s,map,18,3,weight)&&chain_has(s,map,20,3,thirdWeight)&&
               chain_has(s,map,20,4,secondWeight)&&
               dm1cavern_owners(s,weight)==1&&dm1cavern_owners(s,secondWeight)==1&&
               dm1cavern_owners(s,thirdWeight)==1&&
               dm1cavern_owners(s,0x2405u)==1&&dm1cavern_owners(s,0x2848u)==1,
               "the sixth original plate launches its lower-row fireball with unique owners alive");
              fprintf(stderr,"Map8 CHEST_SIXTH_PLATE complete GT%u HP%u/%u/%u\n",
               s->world.gameTick,s->world.party.champions[0].hp.current,
               s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
              if(getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEST_FIREBALL_EXIT")){
               const unsigned short corridorWeight=0x282au;
               int corridorCarried=0;
               for(int hero=0;hero<s->world.party.championCount;hero++)
                for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++)
                 corridorCarried+=(s->world.party.champions[hero].inventory[slot]&0x3fffu)==corridorWeight;
               FD_REQUIRE(corridorCarried==1&&
                dm1cavern_owners(s,corridorWeight)==1&&
                !chain_has(s,map,19,3,corridorWeight),
                "the unique original corridor weight is carried before ordinary retrieval");
               FD_REQUIRE(dm1cavern_wait_step_gate(s)&&pose(s,map,18,3,1)&&
                dm1iron_party_alive(s),
                "the source movement gate settles off the active lower fireball row");
               int initialBusy=1;
               for(int wait=0;wait<32&&initialBusy;wait++){
                initialBusy=0;
                for(int slot=0;slot<PROJECTILE_LIST_CAPACITY;slot++){
                 const struct ProjectileInstance_Compat *p=&s->world.projectiles.entries[slot];
                 initialBusy|=p->reserved3&&p->projectileSubtype==PROJECTILE_SUBTYPE_FIREBALL&&
                  p->mapIndex==map&&(p->mapY==3||p->mapY==4);
                }
                for(int row=0;row<dm1wt_event_rows(s);row++){
                 struct TimelineEvent_Compat e;
                 if(!dm1wt_event_at(s,row,&e)||e.mapIndex!=map)continue;
                 initialBusy|=e.kind==TIMELINE_EVENT_SQUARE_STATE&&e.mapX==22&&
                  (e.mapY==3||e.mapY==4);
                 initialBusy|=e.kind==TIMELINE_EVENT_PROJECTILE_MOVE&&
                  (e.mapY==3||e.mapY==4);
                }
                if(initialBusy){
                 (void)M11_GameView_AdvanceIdleTick(s);
                 FD_REQUIRE(pose(s,map,18,3,1)&&dm1iron_party_alive(s),
                  "the last lower fireball retires while the party waits above it");
                }
               }
               FD_REQUIRE(!initialBusy,"both source firing rows are quiet before inventory input");
               int opened=dm1heal_open_inventory(s,fb,2);
               FD_REQUIRE(opened,"ordinary UI opens the original waterskin carrier inventory");
               int clicked=dm1heal_click_slot(s,fb,18);
               FD_REQUIRE(clicked&&
                (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fffu)==corridorWeight&&
                dm1heal_close_inventory(s,fb,2),
                "ordinary inventory input retrieves the unique original carried corridor weight");
               int frontX=-1,frontY=-1,frontElement=-1,frontItems=-1,frontSummary=-1;
               FD_REQUIRE(M11_GameView_ProbeViewportFloorItemCounts(s,1,0,&frontX,&frontY,
                 &frontElement,&frontItems,&frontSummary)&&frontX==19&&frontY==3&&frontItems==0&&
                s->world.things->sensors[262].sensorType==1&&
                s->world.things->sensors[262].effect==DM1_EFFECT_SET&&
                s->world.things->sensors[262].targetMapX==22&&
                s->world.things->sensors[262].targetMapY==3&&
                s->world.things->sensors[262].targetCell==3,
                "the former third plate is the empty rendered front floor before corridor protection");
               M11_GameView_Draw(s,fb,320,200);
               uint32_t coverDropTick=s->world.gameTick;
               FD_REQUIRE(dm1heal_click(s,fb,120,133)&&s->world.gameTick==coverDropTick+1&&
                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
                chain_has(s,map,19,3,corridorWeight)&&dm1cavern_owners(s,corridorWeight)==1,
                "ordinary F0374 drop covers the third plate with an original carried object");
               int escapedWest=M11_GameView_HandleInput(s,M12_MENU_INPUT_DOWN)!=M11_GAME_INPUT_IGNORED;
               int escapedSouth=escapedWest&&pose(s,map,17,3,1)&&
                M11_GameView_HandleInput(s,M12_MENU_INPUT_STRAFE_RIGHT)!=M11_GAME_INPUT_IGNORED;
               for(int retry=0;retry<3&&escapedSouth&&!pose(s,map,17,4,1)&&
                   dm1iron_party_alive(s);retry++){
                (void)M11_GameView_AdvanceIdleTick(s);
                if(!pose(s,map,17,4,1))
                 escapedSouth=M11_GameView_HandleInput(s,M12_MENU_INPUT_STRAFE_RIGHT)!=M11_GAME_INPUT_IGNORED;
               }
               fprintf(stderr,"Map8 CHEST_FIREBALL_EXIT cover%04x dropTick%u west%d south%d pose%d,%d,d%d GT%u HP%u/%u/%u\n",
                corridorWeight,coverDropTick,escapedWest,escapedSouth,s->world.party.mapX,s->world.party.mapY,
                s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,
                s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
               FD_REQUIRE(escapedWest&&escapedSouth&&pose(s,map,17,4,1)&&dm1iron_party_alive(s),
                "ordinary west and south escape leaves the new upper fireball row alive");
               int lanesBusy=1;
               for(int wait=0;wait<32&&lanesBusy;wait++){
                lanesBusy=0;
                for(int slot=0;slot<PROJECTILE_LIST_CAPACITY;slot++){
                 const struct ProjectileInstance_Compat *p=&s->world.projectiles.entries[slot];
                 lanesBusy|=p->reserved3&&p->projectileSubtype==PROJECTILE_SUBTYPE_FIREBALL&&
                  p->mapIndex==map&&(p->mapY==3||p->mapY==4);
                }
                for(int row=0;row<dm1wt_event_rows(s);row++){
                 struct TimelineEvent_Compat e;
                 if(!dm1wt_event_at(s,row,&e)||e.mapIndex!=map)continue;
                 lanesBusy|=e.kind==TIMELINE_EVENT_SQUARE_STATE&&e.mapX==22&&
                  (e.mapY==3||e.mapY==4);
                 lanesBusy|=e.kind==TIMELINE_EVENT_PROJECTILE_MOVE&&
                  (e.mapY==3||e.mapY==4);
                }
                if(lanesBusy){
                 (void)M11_GameView_AdvanceIdleTick(s);
                 FD_REQUIRE(pose(s,map,17,4,1)&&dm1iron_party_alive(s),
                  "both native fireball rows retire while the party waits off lane");
                }
               }
               FD_REQUIRE(!lanesBusy&&chain_has(s,map,18,3,weight)&&
                chain_has(s,map,19,3,corridorWeight)&&chain_has(s,map,20,3,thirdWeight),
                "the quiet upper crossing has original weights on all three source plates");
               int upperEntry=dm1fd_walk_to_square(s,map,17,3);
               int crossed=upperEntry&&dm1fd_walk_to_square(s,map,21,3);
               fprintf(stderr,"Map8 CHEST_FIREBALL_EXIT crossed%d pose%d,%d,d%d GT%u HP%u/%u/%u\n",
                crossed,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,
                s->world.gameTick,s->world.party.champions[0].hp.current,
                s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
               FD_REQUIRE(crossed&&s->world.party.mapIndex==map&&
                s->world.party.mapX==21&&s->world.party.mapY==3&&dm1iron_party_alive(s)&&
                dm1cavern_owners(s,weight)==1&&dm1cavern_owners(s,secondWeight)==1&&
                dm1cavern_owners(s,thirdWeight)==1&&dm1cavern_owners(s,corridorWeight)==1&&
                dm1cavern_owners(s,0x2405u)==1&&dm1cavern_owners(s,0x2848u)==1,
                "ordinary source movement crosses the spent fireball field with unique owners alive");
               fprintf(stderr,"Map8 CHEST_FIREBALL_EXIT complete GT%u HP%u/%u/%u\n",
                s->world.gameTick,s->world.party.champions[0].hp.current,
                s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
               if(getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEST_NW_ENTRY")){
                int live=dm1fd_plan_square(s,map,8,0,NULL,0);
                int terrain=dm1fd_plan_square(s,map,8,0,NULL,1);
                int doorLive=dm1fd_plan_square(s,map,14,19,NULL,0);
                int doorTerrain=dm1fd_plan_square(s,map,14,19,NULL,1);
                fprintf(stderr,"Map8 CHEST_NW_ENTRY plan live%d terrain%d Door74 live%d terrain%d group74map%d group75map%d group77map%d GT%u\n",
                 live,terrain,doorLive,doorTerrain,
                 locate_group(s,74,NULL,NULL,NULL),locate_group(s,75,NULL,NULL,NULL),
                 locate_group(s,77,NULL,NULL,NULL),s->world.gameTick);
                int reached=live&&dm1fd_walk_to_square(s,map,8,0);
                fprintf(stderr,"Map8 CHEST_NW_ENTRY reached%d pose%d,%d,d%d GT%u HP%u/%u/%u\n",
                 reached,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,
                 s->world.gameTick,s->world.party.champions[0].hp.current,
                 s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
                if(!reached){
                 fprintf(stderr,"Map8 CHEST_NW_ENTRY blocked live%d terrain%d\n",
                  dm1fd_plan_square(s,map,8,0,NULL,0),dm1fd_plan_square(s,map,8,0,NULL,1));
                 for(int gi=70;gi<=77;gi++){
                  int gx=-1,gy=-1,gm=locate_group(s,gi,&gx,&gy,NULL);
                  if(gm==map)fprintf(stderr,"Map8 CHEST_NW_ENTRY group%d at%d,%d hp%u\n",
                   gi,gx,gy,s->world.things->groups[gi].health[0]);
                 }
                }
                FD_REQUIRE(reached&&pose(s,map,8,0,s->world.party.direction)&&
                 dm1iron_party_alive(s)&&dm1cavern_owners(s,0x2405u)==1&&
                 dm1cavern_owners(s,0x2848u)==1,
                 "ordinary source movement reaches the northwest approach with chest and Green Gem alive");
                if(getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEST_NW_SENSOR")){
                 int group75X=-1,group75Y=-1;
                 int group75Map=locate_group(s,75,&group75X,&group75Y,NULL);
                 int sensorLive=dm1fd_plan_square(s,map,3,2,NULL,0);
                 int sensorTerrain=dm1fd_plan_square(s,map,3,2,NULL,1);
                 fprintf(stderr,"Map8 CHEST_NW_SENSOR plan live%d terrain%d group75map%d at%d,%d HP%u GT%u\n",
                  sensorLive,sensorTerrain,group75Map,group75X,group75Y,
                  s->world.things->groups[75].health[0],s->world.gameTick);
                 int sensorReached=sensorLive&&dm1fd_walk_to_square(s,map,3,2);
                 fprintf(stderr,"Map8 CHEST_NW_SENSOR reached%d pose%d,%d,d%d GT%u HP%u/%u/%u\n",
                  sensorReached,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,
                  s->world.gameTick,s->world.party.champions[0].hp.current,
                  s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
                 FD_REQUIRE(sensorReached&&s->world.party.mapIndex==map&&
                  s->world.party.mapX==3&&s->world.party.mapY==2&&
                  dm1iron_party_alive(s)&&s->world.things->sensors[282].sensorType==1&&
                  dm1cavern_owners(s,0x2405u)==1&&dm1cavern_owners(s,0x2848u)==1,
                  "ordinary source movement reaches the original northwest sensor face alive");
                 if(getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEST_NW_SECRET")){
                  unsigned char *secret=&s->world.dungeon->tiles[map].squareData[
                   2*s->world.dungeon->maps[map].height+1];
                  FD_REQUIRE(dm1cavern_face(s,1)&&dm1cavern_wait_step_gate(s)&&
                   ((*secret>>5)&7)==DUNGEON_ELEMENT_FAKEWALL&&(*secret&4u)==0&&
                   s->world.things->sensors[282].sensorType==1&&
                   s->world.things->sensors[282].effect==DM1_EFFECT_SET&&
                   s->world.things->sensors[282].onceOnly&&
                   s->world.things->sensors[282].targetMapX==2&&
                   s->world.things->sensors[282].targetMapY==1,
                   "the original one-shot northwest wall sensor faces its closed fakewall");
                  uint32_t clickTick=s->world.gameTick;
                  FD_REQUIRE(dm1heal_click_wall(s,fb),
                   "ordinary rendered wall click activates the original northwest sensor");
                  int pending=0;
                  for(int row=0;row<dm1wt_event_rows(s);row++){
                   struct TimelineEvent_Compat e;
                   pending+=dm1wt_event_at(s,row,&e)&&
                    e.kind==TIMELINE_EVENT_SQUARE_STATE&&e.mapIndex==map&&
                    e.mapX==2&&e.mapY==1&&e.aux1==DM1_EFFECT_SET;
                  }
                  fprintf(stderr,"Map8 CHEST_NW_SECRET clickTick%u state%02x sensor%d pending%d GT%u HP%u/%u/%u\n",
                   clickTick,*secret,s->world.things->sensors[282].sensorType,pending,
                   s->world.gameTick,s->world.party.champions[0].hp.current,
                   s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
                  FD_REQUIRE(pending||(*secret&4u),
                   "source wall click queues or completes the exact fakewall SET event");
                  for(int wait=0;wait<32&&(*secret&4u)==0;wait++){
                   (void)M11_GameView_AdvanceIdleTick(s);
                   FD_REQUIRE(pose(s,map,3,2,1)&&dm1iron_party_alive(s),
                    "native northwest secret-wall event advances with living original party");
                  }
                  FD_REQUIRE((*secret&4u)!=0&&pose(s,map,3,2,1)&&
                   dm1iron_party_alive(s)&&dm1cavern_owners(s,0x2405u)==1&&
                   dm1cavern_owners(s,0x2848u)==1,
                   "the original northwest fakewall opens through rendered source input");
                  fprintf(stderr,"Map8 CHEST_NW_SECRET complete state%02x sensor%d GT%u HP%u/%u/%u\n",
                   *secret,s->world.things->sensors[282].sensorType,s->world.gameTick,
                   s->world.party.champions[0].hp.current,
                   s->world.party.champions[1].hp.current,
                   s->world.party.champions[2].hp.current);
                  if(getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEST_NW_CHAMBER")){
                   int carrierX=-1,carrierY=-1;
                   int carrierMap=locate_group(s,74,&carrierX,&carrierY,NULL);
                   int chamberLive=dm1fd_plan_square(s,map,1,1,NULL,0);
                   int chamberTerrain=dm1fd_plan_square(s,map,1,1,NULL,1);
                   fprintf(stderr,"Map8 CHEST_NW_CHAMBER plan live%d terrain%d carrierMap%d at%d,%d HP%u slot%04x keyOwners%d GT%u\n",
                    chamberLive,chamberTerrain,carrierMap,carrierX,carrierY,
                    s->world.things->groups[74].health[0],s->world.things->groups[74].slot,
                    dm1cavern_owners(s,0x284bu),s->world.gameTick);
                   int chamberReached=chamberLive&&dm1fd_walk_to_square(s,map,1,1);
                   fprintf(stderr,"Map8 CHEST_NW_CHAMBER reached%d pose%d,%d,d%d GT%u HP%u/%u/%u carrierMap%d\n",
                    chamberReached,s->world.party.mapX,s->world.party.mapY,
                    s->world.party.direction,s->world.gameTick,
                    s->world.party.champions[0].hp.current,
                    s->world.party.champions[1].hp.current,
                    s->world.party.champions[2].hp.current,
                    locate_group(s,74,NULL,NULL,NULL));
                   FD_REQUIRE(chamberReached&&s->world.party.mapIndex==map&&
                    s->world.party.mapX==1&&s->world.party.mapY==1&&
                    dm1iron_party_alive(s)&&(*secret&4u)!=0&&
                    locate_group(s,74,NULL,NULL,NULL)==map&&
                    s->world.things->groups[74].health[0]>0&&
                    s->world.things->groups[74].slot==0x284bu&&
                    dm1cavern_owners(s,0x284bu)==1&&
                    !find_floor_thing(s,map,0x284bu,NULL,NULL)&&
                    dm1cavern_owners(s,0x2405u)==1&&dm1cavern_owners(s,0x2848u)==1,
                    "ordinary movement enters the source NW chamber with its original key carrier alive");
                  }
                 }
                }
               }
              }
             }
            }
           }
          }
         }
        }
       }
      }
      return 1;
     }
     int action=-1,stairX=-1,stairY=-1;
     int stairReachable=secondOpen&&(*door132&7)==0&&dm1fd_plan_down_stair(s,map,9,&action,&stairX,&stairY,0);
     for(int wait=0;secondOpen&&(*door132&7)==0&&!stairReachable&&wait<128&&
         dm1iron_party_alive(s)&&dm1wt_poison(s);wait++){
      if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)break;
      stairReachable=dm1fd_plan_down_stair(s,map,9,&action,&stairX,&stairY,0);
     }
     int staticAction=-1,staticStairX=-1,staticStairY=-1;
     int staticStair=dm1fd_plan_down_stair(s,map,9,&staticAction,&staticStairX,&staticStairY,1);
     fprintf(stderr,"Map8 alternate stair route live%d stair%d,%d first%d static%d stair%d,%d first%d party%d,%d,d%d group73map%d at%d,%d HP%u/%u/%u\n",
      stairReachable,stairX,stairY,action,staticStair,staticStairX,staticStairY,staticAction,
      s->world.party.mapX,s->world.party.mapY,s->world.party.direction,
      locate_group(s,73,&g73x,&g73y,NULL),g73x,g73y,s->world.party.champions[0].hp.current,
      s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
     if(stairReachable&&dm1_pc34_floor_descend_real(s,map)){
      fprintf(stderr,"Map8 assisted campaign reaches map9 through original Door132 and native stair input\n");
      return 1;
     }
    }
   }
   int fixedFiringTile=dm1fd_walk_to_square(s,map,13,30);
   int rusterX=-1,rusterY=-1;unsigned rusterCells=0;
   int rusterMap=locate_group(s,57,&rusterX,&rusterY,&rusterCells);
   fprintf(stderr,"Map8 return to firing corridor fixedTile%d party%d,%d group57 map%d at%d,%d cells%02x\n",
    fixedFiringTile,s->world.party.mapX,s->world.party.mapY,rusterMap,rusterX,rusterY,rusterCells);
   int firingX=rusterX-2,firingY=rusterY;
   int safeApproach=rusterMap==map&&rusterY==30&&firingX>=0&&
    dm1fd_walk_to_square(s,map,firingX,firingY)&&dm1cavern_face(s,1)&&dm1wt_poison(s);
   int water=M11_GameView_GetSkillLevel(s,2,19);
   rusterX=-1;rusterY=-1;rusterCells=0;rusterMap=locate_group(s,57,&rusterX,&rusterY,&rusterCells);
   int rusterOnBeam=rusterMap==map&&rusterY==30&&rusterX==s->world.party.mapX+2&&
    s->world.party.mapY==30&&s->world.party.direction==1&&dm1m4_group(s,map,rusterX,rusterY)==57;
   fprintf(stderr,"Map8 Ruster approach safe%d party%d,%d,d%d group57 map%d at%d,%d cells%02x beam%d WUUF Water%d mana%u HP%u/%u/%u\n",
    safeApproach,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,
    rusterMap,rusterX,rusterY,rusterCells,rusterOnBeam,water,s->world.party.champions[2].mana.current,
    s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,
    s->world.party.champions[2].hp.current);
   if(safeApproach&&rusterOnBeam&&water>=1&&s->world.party.champions[2].mana.current>=11&&
      !s->actionDisabledTicks[2]){
    unsigned hpBefore=s->world.things->groups[57].health[0];
    FD_REQUIRE(dm1des_ven_cast_for_caster(s,fb,2),
     "one ordinary Lo Des Ven attempt pays real Water19 mana against the aligned original Ruster");
    if(dm1des_ven_last_cast_created){
     int pi=dm1des_ven_last_cast_projectile;
     FD_REQUIRE(pi>=0&&pi<PROJECTILE_LIST_CAPACITY,"accepted WUUF cast owns its actual projectile slot");
     FD_REQUIRE(s->world.projectiles.entries[pi].projectileSubtype==PROJECTILE_SUBTYPE_POISON_BOLT&&
       s->world.projectiles.entries[pi].poisonAttack==s->world.projectiles.entries[pi].kineticEnergy&&
       s->world.projectiles.entries[pi].poisonAttack>0,
       "native F0327 Lo Des Ven mirrors C14 kinetic energy as Poison Bolt payload");
     for(int wait=0;wait<8&&s->world.projectiles.entries[pi].reserved3;wait++){
      const struct ProjectileInstance_Compat *p=&s->world.projectiles.entries[pi];
      int gx=-1,gy=-1;unsigned gc=0;(void)locate_group(s,57,&gx,&gy,&gc);
      fprintf(stderr,"Map8 PoisonBolt step%d projectile%d,%d,d%d KE%d stepEnergy%d attack%d poison%d type%d Ruster%d,%d cells%02x HP%u\n",
       wait,p->mapX,p->mapY,p->direction,p->kineticEnergy,p->stepEnergy,p->attack,p->poisonAttack,p->attackTypeCode,gx,gy,gc,
       s->world.things->groups[57].health[0]);
      if(p->mapX==13&&p->mapY==30)
       FD_REQUIRE(p->kineticEnergy==14&&((p->kineticEnergy>>4)+1)==1,
        "actual Ruster contact uses C14 KE14 and F0216 impact attack1");
      FD_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),
       "native Poison Bolt advances with Level 9 groups and party survival still active");
     }
     FD_REQUIRE(s->world.things->groups[57].health[0]==hpBefore,
      "source F0192/Defense100 scales the measured impact attack1 to zero Ruster damage");
     fprintf(stderr,"Map8 paid WUUF Poison Bolt RusterHP%u->%u projectileActive%d tick%u\n",
      hpBefore,s->world.things->groups[57].health[0],
      s->world.projectiles.entries[pi].reserved3,s->world.gameTick);
     int doorAction=-1;
     int doorApproach=dm1fd_plan_square(s,map,17,31,&doorAction,0);
     int staticDoorApproach=-1;
     int staticReachable=dm1fd_plan_square(s,map,17,31,&staticDoorApproach,1);
     fprintf(stderr,"Map8 Door133 west approach (17,31) live%d first%d static%d first%d party%d,%d group57%d,%d HP%u/%u/%u\n",
      doorApproach,doorAction,staticReachable,staticDoorApproach,s->world.party.mapX,
      s->world.party.mapY,rusterX,rusterY,s->world.party.champions[0].hp.current,
      s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
     if(!doorApproach&&s->world.party.mapX==11&&s->world.party.mapY==30&&
        s->world.party.direction==1&&rusterX==13&&rusterY==30){
      unsigned char hp0[3];int front=0,warActor=-1,bestInfluence=-1;
      for(int h=0;h<3;h++)hp0[h]=(unsigned char)s->world.party.champions[h].hp.current;
      for(int wait=0;wait<22&&!front;wait++){
       int gx=-1,gy=-1;unsigned cells=0;
       if(locate_group(s,57,&gx,&gy,&cells)!=map)break;
       if(gx==12&&gy==30){front=1;break;}
       if(!dm1iron_party_alive(s)||s->world.party.champions[0].hp.current<hp0[0]||
          s->world.party.champions[1].hp.current<hp0[1]||s->world.party.champions[2].hp.current<hp0[2])break;
       if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||!dm1wt_poison(s))break;
      }
      rusterX=-1;rusterY=-1;rusterCells=0;rusterMap=locate_group(s,57,&rusterX,&rusterY,&rusterCells);
      fprintf(stderr,"Map8 Ruster follow result front%d GT%u group%d at%d,%d HP%u/%u/%u\n",front,s->world.gameTick,rusterMap,rusterX,rusterY,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
      if(front&&rusterMap==map&&dm1iron_party_alive(s)){
       int x,y,w,h,row=-1;unsigned char actions[3];
       for(int a=0;a<3;a++){
        int influence=M11_GameView_GetSkillLevel(s,a,14);
        if(s->world.party.champions[a].inventory[CHAMPION_SLOT_ACTION_HAND]==THING_NONE&&
           s->world.party.champions[a].direction==s->world.party.direction&&
           !s->actionDisabledTicks[a]&&influence>bestInfluence){warActor=a;bestInfluence=influence;}
       }
       FD_REQUIRE(warActor>=0&&M11_GameView_GetV1ActionIconCellZone(warActor,&x,&y,&w,&h)&&
        dm1heal_click(s,fb,x+w/2,y+h/2)&&M11_GameView_GetActingChampionOrdinal(s)==warActor+1&&
        M11_GameView_GetActingActionIndices(s,actions),"a ready empty-hand champion opens the natural action menu against Ruster");
       for(int a=0;a<3;a++)if(actions[a]==DM1_ACTION_WAR_CRY)row=a;
       FD_REQUIRE(row>=0&&M11_GameView_GetV1ActionMenuRowZone(row,&x,&y,&w,&h)&&
        dm1heal_click(s,fb,x+w/2,y+h/2)&&s->world.things->groups[57].behavior==DM1_BEHAVIOR_FLEE,
        "ordinary WUUF War Cry frightens the front-facing Ruster using the authentic action row");
       fprintf(stderr,"Map8 natural WarCry actor%d Influence%d Ruster HP%u behavior%d GT%u\n",warActor,bestInfluence,s->world.things->groups[57].health[0],s->world.things->groups[57].behavior,s->world.gameTick);
       int lastX=rusterX,lastY=rusterY,lastBehavior=DM1_BEHAVIOR_FLEE,lastDoor=0;
       for(int tick=0;tick<300;tick++){
        unsigned char before[3];for(int h=0;h<3;h++)before[h]=(unsigned char)s->world.party.champions[h].hp.current;
        if(!dm1iron_party_alive(s)||M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||!dm1wt_poison(s))break;
        rusterX=-1;rusterY=-1;rusterCells=0;rusterMap=locate_group(s,57,&rusterX,&rusterY,&rusterCells);
        int action=-1,liveDoor=dm1fd_plan_square(s,map,17,31,&action,0);
        int behavior=s->world.things->groups[57].behavior;
        int renewedFear=0;
        if(behavior==DM1_BEHAVIOR_ATTACK&&rusterMap==map&&
           (s->world.party.mapX!=rusterX||s->world.party.mapY!=rusterY)){
         int actor=-1,influenceBest=-1,ax,ay,aw,ah,warRow=-1;unsigned char warActions[3];
         for(int a=0;a<3;a++){
          int influence=M11_GameView_GetSkillLevel(s,a,14);
          if(s->world.party.champions[a].inventory[CHAMPION_SLOT_ACTION_HAND]==THING_NONE&&
             s->world.party.champions[a].direction==s->world.party.direction&&
             !s->actionDisabledTicks[a]&&influence>influenceBest){actor=a;influenceBest=influence;}
         }
         if(actor>=0&&M11_GameView_GetV1ActionIconCellZone(actor,&ax,&ay,&aw,&ah)&&
            dm1heal_click(s,fb,ax+aw/2,ay+ah/2)&&
            M11_GameView_GetActingChampionOrdinal(s)==actor+1&&
            M11_GameView_GetActingActionIndices(s,warActions)){
          for(int a=0;a<3;a++)if(warActions[a]==DM1_ACTION_WAR_CRY)warRow=a;
          if(warRow>=0&&M11_GameView_GetV1ActionMenuRowZone(warRow,&ax,&ay,&aw,&ah)&&
             dm1heal_click(s,fb,ax+aw/2,ay+ah/2)&&
             s->world.things->groups[57].behavior==DM1_BEHAVIOR_FLEE){
           renewedFear=1;behavior=DM1_BEHAVIOR_FLEE;
           fprintf(stderr,"Map8 follows with renewed natural WarCry actor%d Ruster%d,%d GT%u HP%u/%u/%u\n",actor,rusterX,rusterY,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
          }
         }
        }
        if(rusterX!=lastX||rusterY!=lastY||behavior!=lastBehavior||liveDoor!=lastDoor){
         fprintf(stderr,"Map8 fleeing Ruster GT%u at%d,%d behavior%d liveDoor%d HP%u/%u/%u\n",s->world.gameTick,rusterX,rusterY,behavior,liveDoor,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
         if(behavior==DM1_BEHAVIOR_FLEE&&rusterMap==map&&
            (s->world.party.mapX!=lastX||s->world.party.mapY!=lastY)&&
            dm1fd_walk_to_square(s,map,lastX,lastY)){
          fprintf(stderr,"Map8 follows fleeing Ruster into vacated square%d,%d GT%u\n",lastX,lastY,s->world.gameTick);
          rusterX=-1;rusterY=-1;rusterCells=0;rusterMap=locate_group(s,57,&rusterX,&rusterY,&rusterCells);
          liveDoor=dm1fd_plan_square(s,map,17,31,&action,0);
         }
         lastX=rusterX;lastY=rusterY;lastBehavior=s->world.things->groups[57].behavior;lastDoor=liveDoor;
        }
        if(liveDoor)break;
        if(!renewedFear&&(s->world.party.champions[0].hp.current<before[0]||s->world.party.champions[1].hp.current<before[1]||s->world.party.champions[2].hp.current<before[2]))break;
       }
       int action=-1,liveDoor=dm1fd_plan_square(s,map,17,31,&action,0);
       if(liveDoor){
        FD_REQUIRE(dm1fd_walk_to_square(s,map,17,31)&&dm1cavern_face(s,1),"normal movement reaches Door133's west button after Ruster leaves the corridor");
        unsigned char *door=&s->world.dungeon->tiles[map].squareData[18*s->world.dungeon->maps[map].height+31];
        M11_GameView_Draw(s,fb,320,200);
        FD_REQUIRE((*door&7)==4&&dm1heal_click(s,fb,167,81),"the original Door133 button receives normal rendered input");
        for(int wait=0;wait<64&&(*door&7);wait++)FD_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"Door133 animation advances with party survival active");
        FD_REQUIRE((*door&7)==0&&dm1iron_party_alive(s),"Door133 opens through its actual west-side button");
       }else if(rusterMap==map&&rusterX==17&&rusterY==31&&
                s->world.party.mapX==16&&s->world.party.mapY==31&&s->world.party.direction==1){
        unsigned char *door=&s->world.dungeon->tiles[map].squareData[18*s->world.dungeon->maps[map].height+31];
        M11_GameView_Draw(s,fb,320,200);
        int click=(*door&7)==4&&dm1heal_click(s,fb,167,81);
        for(int wait=0;click&&wait<64&&(*door&7);wait++)if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||!dm1wt_poison(s))break;
        fprintf(stderr,"Map8 Door133 button probe from16,31 past Ruster click%d doorState%d group%d,%d behavior%d HP%u/%u/%u\n",click,*door&7,rusterX,rusterY,s->world.things->groups[57].behavior,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
       }else{
        int aligned=dm1fd_walk_to_square(s,map,14,31);
        fprintf(stderr,"Map8 Door133 still blocked after 300-tick Ruster fear sequence; Ruster%d,%d behavior%d approach14,31=%d HP%u/%u/%u\n",rusterX,rusterY,s->world.things->groups[57].behavior,aligned,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
       }
      }
     }
    }else{
     fprintf(stderr,"Map8 WUUF Poison Bolt failed the source practice roll after paying 11 mana; RusterHP%u\n",
      s->world.things->groups[57].health[0]);
    }
   }else{
    fprintf(stderr,"Map8 no Poison Bolt attempted: source alignment, Water skill, action gate or mana check failed\n");
   }
   break;
  }
  item=F0512_DUNGEON_GetThingNext_Compat(s->world.things,item);
 }
 FD_REQUIRE(foundScroll,"the original west-door pocket contains its authentic readable scroll");
 return 1;
}
static int dm1fd_walk_with_native_route_combat(M11_GameViewState *s,unsigned char *fb,int map,int x,int y);
static int dm1fd_unlock_solid(M11_GameViewState *s,unsigned char *fb)
{
 const int map=7,sensorIndex=225,wallX=1,wallY=11,doorX=2,doorY=12;const unsigned short key=0x284d;
 FD_REQUIRE(s->world.party.mapIndex==map&&dm1cavern_owners(s,key)==1&&dm1iron_party_alive(s),"the original Solid key remains uniquely carried");
 int reachedLock=dm1fd_walk_to_square(s,map,2,11);
 if(!reachedLock&&(getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_ARRIVAL_ONLY")||getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_AFTER_REST")))
  reachedLock=dm1fd_evade(s,map,2,11,8);
 if(!reachedLock){
  int action=-1,terrain=dm1fd_plan_square(s,map,2,11,&action,1);
  fprintf(stderr,"Map7 Solid lock approach terrain%d pose%d,%d\n",terrain,s->world.party.mapX,s->world.party.mapY);
  if(!terrain)return 0;
  int saved=dm1fd_tomb_return_hunt;dm1fd_tomb_return_hunt=1;
  int reached=dm1fd_walk_with_native_route_combat(s,fb,map,2,11);
  dm1fd_tomb_return_hunt=saved;
  if(!reached)return 0;
 }
 FD_REQUIRE(dm1cavern_face(s,3),"ordinary turns face the original keyhole from its west-facing corridor side");
 FD_REQUIRE(dm1gem_retrieve(s,fb,key)&&(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==key,"ordinary inventory UI retrieves the same original Solid key for its door");
 const struct DungeonSensor_Compat original=s->world.things->sensors[sensorIndex];unsigned char *raw=s->world.things->rawThingData[THING_TYPE_SENSOR]+sensorIndex*8;unsigned char before[8],expected[8],payload[2];unsigned char *keyRaw=s->world.things->rawThingData[THING_TYPE_JUNK]+THING_GET_INDEX(key)*4;
 FD_REQUIRE(original.sensorType==4&&original.sensorData==178&&original.onceOnly&&original.effect==0&&original.value==1&&!original.localEffect&&!original.revertEffect&&original.targetMapX==doorX&&original.targetMapY==doorY&&chain_has(s,map,wallX,wallY,(unsigned short)((THING_TYPE_SENSOR<<10)|sensorIndex))&&(s->world.dungeon->tiles[map].squareData[doorX*s->world.dungeon->maps[map].height+doorY]&7)==4,"map7's original C004 Once sensor225 targets the closed door at(2,12)");
 memcpy(before,raw,8);memcpy(expected,before,8);expected[2]&=0x80;memcpy(payload,keyRaw+2,2);M11_GameView_Draw(s,fb,320,200);int x,y,w,h;uint32_t due=s->world.gameTick+1;
 FD_REQUIRE(M11_GameView_GetD1CWallOrnamentZone(s,&x,&y,&w,&h)&&dm1fd_events(s,map,doorX,doorY,due,0)==0&&dm1heal_click(s,fb,x+w/2,33+y+h/2)&&dm1fd_events(s,map,doorX,doorY,due,0)==1,"ordinary rendered keyhole input consumes the key and queues exactly one delayed SET for its original door");
 FD_REQUIRE((DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==0x3fff&&dm1cavern_owners(s,key)==0&&dm1topaz_word(keyRaw)==THING_NONE&&s->world.things->junks[THING_GET_INDEX(key)].next==THING_NONE&&memcmp(payload,keyRaw+2,2)==0&&s->world.things->sensors[sensorIndex].sensorType==0&&memcmp(raw,expected,8)==0,"Once disables only native sensor225 and retires the exact Solid item owner");
 unsigned char *door=&s->world.dungeon->tiles[map].squareData[doorX*s->world.dungeon->maps[map].height+doorY];for(int i=0;i<64&&(*door&7);i++)FD_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"the source door animation and party poison continue while Solid opens Door");
 FD_REQUIRE((*door&7)==0&&dm1iron_party_alive(s),"the actual consumed Solid Key opens its native map7 door with all heroes alive");
 fprintf(stderr,"Map7 actual Solid178 lock sensor%d wall%d,%d Door%d,%d open GT%u HP%u/%u/%u\n",sensorIndex,wallX,wallY,doorX,doorY,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 1;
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
/* Door 152 is the buttonless exit from the Arena's northern key chamber. */
static int dm1fd_arena_stow_action_hand(M11_GameViewState *s,unsigned char *fb,unsigned short weapon)
{
 return weapon!=THING_NONE&&s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==weapon&&
  dm1cavern_owners(s,weapon)==1&&dm1heal_open_inventory(s,fb,1)&&
  dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND)&&
  (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==(weapon&0x3fff)&&
  s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==THING_NONE&&
  dm1heal_close_inventory(s,fb,1)&&dm1gem_store(s,fb)&&dm1cavern_owners(s,weapon)==1;
}
static int dm1fd_arena_equip_axe(M11_GameViewState *s,unsigned char *fb)
{
 return s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==THING_NONE&&
  dm1cavern_owners(s,0x141e)==1&&dm1gem_retrieve(s,fb,0x141e)&&
  dm1heal_open_inventory(s,fb,1)&&dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND)&&
  (s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]&0x3fff)==0x141e&&
  DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
  dm1heal_close_inventory(s,fb,1)&&dm1cavern_owners(s,0x141e)==1;
}
static int dm1fd_open_arena_exit(M11_GameViewState *s,unsigned char *fb)
{
 const int map=7,xDoor=16,yDoor=5,index=152;
 unsigned char *tile=&s->world.dungeon->tiles[map].squareData[xDoor*s->world.dungeon->maps[map].height+yDoor];
 unsigned char *raw=s->world.things->rawThingData[THING_TYPE_DOOR]+index*4,before[4];
 unsigned short katana=s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND];
 if((*tile&7)==5)return 1;
 FD_REQUIRE(s->world.party.mapIndex==map&&(*tile&7)==4&&chain_has(s,map,xDoor,yDoor,index)&&
  !s->world.things->doors[index].button&&s->world.things->doors[index].meleeDestructible&&
  s->world.things->doors[index].magicDestructible,"original Arena exit is a destructible buttonless door");
 memcpy(before,raw,4);
 FD_REQUIRE(dm1fd_walk_to_square(s,map,16,4)&&dm1cavern_face(s,2),
  "ordinary movement reaches and faces the original Arena exit");
 for(int attempt=0;attempt<32&&(*tile&7)==4;attempt++){
  if(s->world.party.champions[1].stamina.current<s->world.party.champions[1].stamina.maximum/2){
   unsigned short hand=s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND];
   FD_REQUIRE(dm1fd_arena_stow_action_hand(s,fb,hand)&&
    s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==THING_NONE,
    "ordinary inventory input stows the original action-hand weapon before native REST");
   FD_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&s->resting,
    "ordinary rest prepares Axe stamina with the action hand empty");
   for(int wait=0;wait<1024&&s->resting&&s->world.party.champions[1].stamina.current<s->world.party.champions[1].stamina.maximum*3/4;wait++)
    (void)M11_GameView_AdvanceIdleTick(s);
   if(s->resting)(void)M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE);
   FD_REQUIRE(!s->resting&&s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==THING_NONE&&
    dm1cavern_owners(s,0x141e)==1,"ordinary REST ends with the original Axe still uniquely owned");
  }
  for(int wait=0;wait<128&&s->actionDisabledTicks[1];wait++)
   (void)M11_GameView_AdvanceIdleTick(s);
  unsigned short hand=s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND];
  FD_REQUIRE((hand==THING_NONE?dm1fd_arena_equip_axe(s,fb):
   (hand&0x3fff)==0x141e?1:dm1g3_equip(s,fb,hand,0x141e))&&
   (s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]&0x3fff)==0x141e&&
   dm1cavern_owners(s,0x141e)==1,
   "ordinary inventory input equips the unique original Axe only after recovery");
  int x,y,w,h,row=-1;unsigned char actions[3];
  FD_REQUIRE(dm1iron_party_alive(s)&&dm1gem_formation(s,fb)&&dm1iron_actor_can_reach(s),
   "ordinary Axe fighter remains alive and source-reachable after formation");
  FD_REQUIRE(M11_GameView_GetV1ActionIconCellZone(1,&x,&y,&w,&h)&&dm1heal_click(s,fb,x+w/2,y+h/2)&&
   M11_GameView_GetActingChampionOrdinal(s)==2&&M11_GameView_GetActingActionIndices(s,actions),
   "ordinary Axe action menu is available at the door");
  for(int a=0;a<3;a++)if(actions[a]==DM1_ACTION_CHOP||actions[a]==DM1_ACTION_SWING){row=a;break;}
  uint32_t tick=s->world.gameTick;
  int zone=row>=0&&M11_GameView_GetV1ActionMenuRowZone(row,&x,&y,&w,&h);
  int click=zone?dm1heal_click(s,fb,x+w/2,y+h/2):0;
  fprintf(stderr,"Map7 Door152 strike attempt%d actions%u,%u,%u row%d zone%d click%d tick%u->%u queue%d receiptValid%d receiptDoor%d receiptActor%d receiptAction%d\n",
   attempt,actions[0],actions[1],actions[2],row,zone,click,tick,s->world.gameTick,
   s->dm1V1MovementPipeline.commandQueue.count,s->lastTickResult.closedDoorMelee.valid,
   s->lastTickResult.closedDoorMelee.doorThingIndex,s->lastTickResult.closedDoorMelee.championIndex,
   s->lastTickResult.closedDoorMelee.actionIndex);
  FD_REQUIRE(row>=0&&zone&&click&&s->lastTickResult.closedDoorMelee.valid&&
   s->lastTickResult.closedDoorMelee.doorThingIndex==index,"actual Axe strike targets Door152");
  int queued=dm1g3_events(s,TIMELINE_EVENT_DOOR_DESTRUCTION,xDoor,yDoor,-1,tick+2);
  fprintf(stderr,"Map7 Door152 attempt%d action%d tick%u queued%d stamina%u tile%02x\n",
   attempt,actions[row],tick,queued,s->world.party.champions[1].stamina.current,*tile);
  for(int wait=0;wait<8&&s->world.gameTick<tick+3;wait++)(void)M11_GameView_AdvanceIdleTick(s);
 }
 fprintf(stderr,"Map7 Door152 result tile%02x rawSame%d GT%u weapon%04x\n",*tile,memcmp(before,raw,4)==0,s->world.gameTick,s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]);
 FD_REQUIRE((*tile&7)==5&&memcmp(before,raw,4)==0&&dm1g3_equip(s,fb,0x141e,katana),
  "native door destruction completes and ordinary UI restores the Katana");
 fprintf(stderr,"Map7 actual Door152 destroyed GT%u\n",s->world.gameTick);
 return 1;
}
static int dm1_pc34_floor_descend_real(M11_GameViewState *s,int fromMap)
{
 static const int moves[6]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT,MOVE_TURN_RIGHT,MOVE_TURN_LEFT};
 static const M12_MenuInput inputs[6]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_TURN_RIGHT,M12_MENU_INPUT_TURN_LEFT};
 int toMap=fromMap+1,action=-1,stairX=-1,stairY=-1,routeInputs=0;
 for(int n=0;n<512;n++){
  FD_REQUIRE(s->world.party.mapIndex==fromMap&&dm1cavern_wait_step_gate(s)&&dm1wt_poison(s),"native floor gates and party poison stay live while replanning against actual groups");
  FD_REQUIRE(dm1fd_plan_down_stair(s,fromMap,toMap,&action,&stairX,&stairY,0),"source F0154/F0155 data and ordinary movement expose a reachable down stair to the next map");if(action<0)break;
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
/* Test-only shortcut: skip the remaining encounters and route puzzles while
 * preserving the original stair resolver and M11 transition input. Each
 * forced approach is reported as cheated and must never count as natural
 * gameplay coverage. */
static int dm1fd_cheat_descend_remaining_maps(M11_GameViewState *s)
{
 if(!s||!s->world.dungeon)return 0;
 const int count=s->world.dungeon->header.mapCount;
 static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
 if(count<2)return 0;
 for(int from=s->world.party.mapIndex;from<count-1;from++){
  int sx=-1,sy=-1,px=-1,py=-1,pd=-1;struct StairsTransitionResult_Compat expected;
  const struct DungeonMapDesc_Compat *map=&s->world.dungeon->maps[from];
  for(int x=0;x<map->width&&sx<0;x++)for(int y=0;y<map->height&&sx<0;y++){
   unsigned char tile=s->world.dungeon->tiles[from].squareData[x*map->height+y];
   if(((tile>>5)&7)!=DUNGEON_ELEMENT_STAIRS)continue;
   struct PartyState_Compat on=s->world.party;on.mapIndex=from;on.mapX=x;on.mapY=y;
   struct StairsTransitionResult_Compat r;
   if(!F0705_MOVEMENT_ResolveStairsTransition_Compat(s->world.dungeon,&on,&r)||!r.transitioned||r.stairUp||r.toMapIndex!=from+1)continue;
   for(int d=0;d<4&&px<0;d++){
    int ax=x-dx[d],ay=y-dy[d];if(ax<0||ay<0||ax>=map->width||ay>=map->height)continue;
    struct PartyState_Compat approach=s->world.party;approach.mapIndex=from;approach.mapX=ax;approach.mapY=ay;approach.direction=d;
    struct MovementResult_Compat edge;
    if(F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&approach,MOVE_FORWARD,&edge)&&edge.newMapIndex==from&&edge.newMapX==x&&edge.newMapY==y){sx=x;sy=y;px=ax;py=ay;pd=d;expected=r;}
   }
  }
  if(px<0){fprintf(stderr,"Map%d CHEAT traversal failed to find a source down stair to map%d\n",from,from+1);return 0;}
  s->world.party.mapIndex=from;s->world.party.mapX=px;s->world.party.mapY=py;s->world.party.direction=pd;
  for(int h=0;h<s->world.party.championCount;h++)s->world.party.champions[h].hp.current=s->world.party.champions[h].hp.maximum;
  struct PartyState_Compat on=s->world.party;struct MovementResult_Compat edge;struct StairsTransitionResult_Compat actual;
  if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&on,MOVE_FORWARD,&edge)||edge.newMapIndex!=from||edge.newMapX!=sx||edge.newMapY!=sy){fprintf(stderr,"Map%d CHEAT stair edge rejected at%d,%d,d%d\n",from,px,py,pd);return 0;}
  on.mapX=sx;on.mapY=sy;on.direction=edge.newDirection;
  if(!F0705_MOVEMENT_ResolveStairsTransition_Compat(s->world.dungeon,&on,&actual)||!actual.transitioned||actual.toMapIndex!=from+1||actual.newMapX!=expected.newMapX||actual.newMapY!=expected.newMapY)return 0;
  if(M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)==M11_GAME_INPUT_IGNORED||s->world.party.mapIndex!=from+1||s->world.party.mapX!=actual.newMapX||s->world.party.mapY!=actual.newMapY){fprintf(stderr,"Map%d CHEAT M11 stair handoff failed to map%d\n",from,from+1);return 0;}
  fprintf(stderr,"Map%d CHEAT traversal -> map%d via source stair%d,%d; original F0705 resolver and M11 handoff verified\n",from,from+1,sx,sy);
 }
 return s->world.party.mapIndex==count-1;
}
#undef FD_REQUIRE
#endif
