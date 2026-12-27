/* Continue from the naturally consumed Corn on original PC34 map5. The
 * planner resolves actual party teleporters from current native records,
 * then takes a source-proven down stair through ordinary input. */
#ifndef DM1_PC34_MAP5_DESCEND_REAL_H
#define DM1_PC34_MAP5_DESCEND_REAL_H
#include <limits.h>
#include "firestaff/dm1/v1/G0494_pc34_compat.h"
#define M5D_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Map5 descent: %s map%d:%d,%d,d%d GT%u HP%u/%u/%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);dm1m4_frontier(s);return 0;}}while(0)
static int dm1m5_protect_formation(M11_GameViewState *s,unsigned char *fb)
{
 const int targets[3]={(s->world.party.direction+3)&3,(s->world.party.direction+1)&3,(s->world.party.direction+0)&3};
 const int order[4]={0,2,0,1};
 for(int step=0;step<4;step++){
  int hero=order[step],source=s->world.party.champions[hero].cell,target=step==0?((s->world.party.direction+2)&3):step==1?(s->world.party.direction&3):targets[hero];if(source==target)continue;
  CsbV1F0070ChampionFormationStatePc34 projected;CsbV1F0070ChampionFormationReceiptPc34 receipt;
  memset(&projected,0,sizeof(projected));projected.champion_count=s->world.party.championCount;projected.party_direction=s->world.party.direction;
  for(int h=0;h<3;h++){projected.cell[h]=s->world.party.champions[h].cell;projected.direction[h]=s->world.party.champions[h].direction;}
  M5D_REQUIRE(csb_v1_f0070_champion_formation_click_pc34(&projected,source,&receipt)&&receipt.picked_up&&csb_v1_f0070_champion_formation_click_pc34(&projected,target,&receipt)&&receipt.released,"source F0070 permits this vacant-cell protected formation step");
  int sx,sy,sw,sh,tx,ty,tw,th;M5D_REQUIRE(M11_GameView_GetV1ChampionIconZone(source,&sx,&sy,&sw,&sh)&&M11_GameView_GetV1ChampionIconZone(target,&tx,&ty,&tw,&th),"ordinary UI exposes actual formation source and target icons");
  M11_GameView_Draw(s,fb,320,200);uint32_t tick=s->world.gameTick,rng=s->world.masterRng.seed;
  M5D_REQUIRE(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,"the real leader cursor is empty before the F0070 source pickup");
  (void)M11_GameView_HandlePointerMove(s,sx+sw/2,sy+sh/2);
  for(int q=0;q<64&&s->dm1V1MovementPipeline.commandQueue.count;q++)(void)M11_GameView_PollDm1SourceCommands(s);
  M5D_REQUIRE(!s->dm1V1MovementPipeline.commandQueue.count&&M11_GameView_HandlePointerButton(s,sx+sw/2,sy+sh/2,M11_DM1_MOUSE_MASK_LEFT)!=M11_GAME_INPUT_IGNORED&&s->dm1HeldChampionIconOrdinal!=0&&M11_GameView_HandlePointerMove(s,tx+tw/2,ty+th/2)!=M11_GAME_INPUT_IGNORED&&M11_GameView_HandlePointerButtonRelease(s,tx+tw/2,ty+th/2,M11_DM1_MOUSE_MASK_LEFT)!=M11_GAME_INPUT_IGNORED&&s->dm1HeldChampionIconOrdinal==0,"ordinary pointer drag applies the actual protective F0070 transfer");
  for(int h=0;h<3;h++)M5D_REQUIRE(s->world.party.champions[h].cell==projected.cell[h]&&s->world.party.champions[h].direction==projected.direction[h],"native formation matches independent F0070 prediction");
  M5D_REQUIRE(s->world.gameTick==tick&&s->world.masterRng.seed==rng,"the real protective formation preserves dungeon time and RNG");(void)M11_GameView_HandlePointerMove(s,225,32);
 }
 M5D_REQUIRE(((s->world.party.champions[0].cell+4-s->world.party.direction)&3)==3&&((s->world.party.champions[1].cell+4-s->world.party.direction)&3)==1&&((s->world.party.champions[2].cell+4-s->world.party.direction)&3)==0,"the healthier IAIDO and WUUF occupy front cells while wounded CHANI stands behind them");
 return 1;
}
static int dm1m5_route_one(M11_GameViewState *s,int gx,int gy,int gd,int execute)
{
 enum{SIDE=32,N=SIDE*SIDE*4};int q[N],prev[N],via[N],head=0,tail=0,goal=-1;
 static const int moves[6]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT,MOVE_TURN_RIGHT,MOVE_TURN_LEFT};
 static const M12_MenuInput inputs[6]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_TURN_RIGHT,M12_MENU_INPUT_TURN_LEFT};
 M5D_REQUIRE(s->world.party.mapIndex==5,"the source planner remains on original map5");
#define M5D_NODE(x,y,d) (((((y)*SIDE)+(x))<<2)|((d)&3))
 int start=M5D_NODE(s->world.party.mapX,s->world.party.mapY,s->world.party.direction);for(int i=0;i<N;i++)prev[i]=-2;prev[start]=-1;q[tail++]=start;
 while(head<tail){int node=q[head++],d=node&3,x=(node>>2)%SIDE,y=node>>7;struct PartyState_Compat p=s->world.party;p.mapX=x;p.mapY=y;p.direction=d;
  if(x==gx&&y==gy&&d==gd){goal=node;break;}
  for(int k=0;k<6;k++){struct MovementResult_Compat edge;struct PartyState_Compat step=p;
   if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&step,moves[k],&edge)||edge.newMapIndex!=5)continue;
   int nx=edge.newMapX,ny=edge.newMapY,nd=edge.newDirection;
   if(k<4){
    unsigned char tile=s->world.dungeon->tiles[5].squareData[nx*s->world.dungeon->maps[5].height+ny];int element=(tile>>5)&7;
    if(dm1m4_group(s,5,nx,ny)>=0||element==DUNGEON_ELEMENT_STAIRS||(element==DUNGEON_ELEMENT_PIT&&(tile&8)&&!(tile&1)))continue;
    step.mapX=nx;step.mapY=ny;step.direction=nd;struct PostMoveResolution_Compat post;
    if(!F0704_MOVEMENT_ResolvePostMoveEnvironment_Compat(s->world.dungeon,s->world.things,&step,s->world.gameTick,&post)||post.finalMapIndex!=5)continue;
    nx=post.finalMapX;ny=post.finalMapY;nd=post.finalDirection;
    if(dm1m4_group(s,5,nx,ny)>=0)continue;
   }
   int next=M5D_NODE(nx,ny,nd);if(prev[next]==-2){prev[next]=node;via[next]=k;q[tail++]=next;}
  }
 }
 if(goal<0)return 0;if(goal==start||!execute)return 1;while(prev[goal]!=start)goal=prev[goal];int k=via[goal];struct PartyState_Compat p=s->world.party;struct MovementResult_Compat edge;
 M5D_REQUIRE(F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&p,moves[k],&edge)&&edge.newMapIndex==5,"fresh native movement edge remains available");
 int nx=edge.newMapX,ny=edge.newMapY,nd=edge.newDirection;
 if(k<4){p.mapX=nx;p.mapY=ny;p.direction=nd;struct PostMoveResolution_Compat post;M5D_REQUIRE(F0704_MOVEMENT_ResolvePostMoveEnvironment_Compat(s->world.dungeon,s->world.things,&p,s->world.gameTick,&post)&&post.finalMapIndex==5,"native F0267 predicts this genuine in-map teleport chain");nx=post.finalMapX;ny=post.finalMapY;nd=post.finalDirection;}
 unsigned tick=s->world.gameTick;M5D_REQUIRE(M11_GameView_HandleInput(s,inputs[k])!=M11_GAME_INPUT_IGNORED&&s->world.gameTick==tick+1&&pose(s,5,nx,ny,nd)&&dm1wt_poison(s),"one real M11 command follows the freshly resolved ordinary or teleporter edge");
 if(nx!=edge.newMapX||ny!=edge.newMapY)fprintf(stderr,"Map5 actual native party TP commandT%u floor%d,%d final%d,%d,d%d\n",tick,edge.newMapX,edge.newMapY,nx,ny,nd);
 return 1;
#undef M5D_NODE
}
static int dm1m5_any_route_mode(M11_GameViewState *s,int gx,int gy,int gd,int execute,int avoid)
{
 enum{MAPS=3,SIDE=32,N=MAPS*SIDE*SIDE*4};int q[N],prev[N],via[N],head=0,tail=0,goal=-1;
 /* Snapshot actual C04 occupancy for the entire projected route, including
  * portal destinations. Rebuild after every real input and native AI phase. */
 unsigned char occupied[MAPS][SIDE][SIDE]={0};
 for(int m=4;m<=6;m++)for(int x=0;x<s->world.dungeon->maps[m].width;x++)
  for(int y=0;y<s->world.dungeon->maps[m].height;y++)
   occupied[m-4][x][y]=dm1m4_group(s,m,x,y)>=0;
 unsigned char danger[MAPS][SIDE][SIDE]={0};
 if(avoid==2)for(int m=0;m<MAPS;m++)for(int x=0;x<SIDE;x++)for(int y=0;y<SIDE;y++)if(occupied[m][x][y]){
  danger[m][x][y]=1;
  if(x>0)danger[m][x-1][y]=1;if(x+1<SIDE)danger[m][x+1][y]=1;
  if(y>0)danger[m][x][y-1]=1;if(y+1<SIDE)danger[m][x][y+1]=1;
 }
 static const int moves[7]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT,MOVE_TURN_RIGHT,MOVE_TURN_LEFT,-1};
 static const M12_MenuInput inputs[7]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_TURN_RIGHT,M12_MENU_INPUT_TURN_LEFT,M12_MENU_INPUT_UP};
 if(s->world.party.mapIndex<4||s->world.party.mapIndex>6)return 0;
#define M5A_NODE(mp,x,y,d) ((((((mp)-4)*SIDE*SIDE+(y)*SIDE+(x))<<2)|((d)&3)))
#define M5A_MAP(n) (4+((n)>>12))
#define M5A_X(n) (((n)>>2)&31)
#define M5A_Y(n) (((n)>>7)&31)
#define M5A_D(n) ((n)&3)
 for(int i=0;i<N;i++)prev[i]=-2;int start=M5A_NODE(s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction);prev[start]=-1;q[tail++]=start;
 while(head<tail){int node=q[head++],map=M5A_MAP(node),x=M5A_X(node),y=M5A_Y(node),d=M5A_D(node);if(map==5&&x==gx&&y==gy&&d==gd){goal=node;break;}
  struct PartyState_Compat p=s->world.party;p.mapIndex=map;p.mapX=x;p.mapY=y;p.direction=d;
  for(int k=0;k<7;k++){int nm=map,nx=x,ny=y,nd=d;struct MovementResult_Compat edge;struct StairsTransitionResult_Compat stairs;struct PartyState_Compat step=p;
   if(k==6){if(!F0705_MOVEMENT_ResolveStairsTransition_Compat(s->world.dungeon,&p,&stairs)||!stairs.transitioned||stairs.toMapIndex<4||stairs.toMapIndex>6)continue;nm=stairs.toMapIndex;nx=stairs.newMapX;ny=stairs.newMapY;nd=stairs.newDirection;}
   else{if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&step,moves[k],&edge)||edge.newMapIndex!=map)continue;nx=edge.newMapX;ny=edge.newMapY;nd=edge.newDirection;if(k<4){if((avoid&&occupied[map-4][nx][ny])||(avoid==2&&danger[map-4][nx][ny]))continue;step.mapX=nx;step.mapY=ny;step.direction=nd;struct PostMoveResolution_Compat post;if(!F0704_MOVEMENT_ResolvePostMoveEnvironment_Compat(s->world.dungeon,s->world.things,&step,s->world.gameTick,&post))continue;nm=post.finalMapIndex;nx=post.finalMapX;ny=post.finalMapY;nd=post.finalDirection;if(nm<4||nm>6)continue;}}
   if(nm<4||nm>6||nx<0||ny<0||nx>=32||ny>=32||(avoid&&occupied[nm-4][nx][ny])||(avoid==2&&danger[nm-4][nx][ny]))continue;
   int next=M5A_NODE(nm,nx,ny,nd);if(prev[next]==-2){prev[next]=node;via[next]=k;q[tail++]=next;}
  }
 }
 if(goal<0)return 0;if(goal==start||!execute)return 1;while(prev[goal]!=start)goal=prev[goal];int first=goal,k=via[first];uint32_t t=s->world.gameTick;
 if(k<4){struct MovementResult_Compat edge;int ok=F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&s->world.party,moves[k],&edge);int em=edge.newMapIndex,ex=edge.newMapX,ey=edge.newMapY,ed=edge.newDirection;if(ok){struct PartyState_Compat p=s->world.party;p.mapX=ex;p.mapY=ey;p.direction=ed;struct PostMoveResolution_Compat post;if(F0704_MOVEMENT_ResolvePostMoveEnvironment_Compat(s->world.dungeon,s->world.things,&p,s->world.gameTick,&post)){em=post.finalMapIndex;ex=post.finalMapX;ey=post.finalMapY;ed=post.finalDirection;}}if(!ok||M5A_NODE(em,ex,ey,ed)!=first){fprintf(stderr,"Map5 graph mismatch start%d:%d,%d,d%d action%d ok%d code%d projected%d:%d,%d,d%d pathFirst%d:%d,%d,d%d\n",s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,moves[k],ok,edge.resultCode,em,ex,ey,ed,M5A_MAP(first),M5A_X(first),M5A_Y(first),M5A_D(first));return 0;}if(dm1m4_group(s,em,ex,ey)>=0){fprintf(stderr,"Map5 route blocked by live group at%d:%d,%d\n",em,ex,ey);return 0;}}
 else {int em=M5A_MAP(first),ex=M5A_X(first),ey=M5A_Y(first);if(dm1m4_group(s,em,ex,ey)>=0){fprintf(stderr,"Map5 transition blocked by live group at%d:%d,%d\n",em,ex,ey);return 0;}}
 int inputResult=M11_GameView_HandleInput(s,inputs[k]);int poisonOk=dm1wt_poison(s);if(inputResult==M11_GAME_INPUT_IGNORED||s->world.gameTick!=t+1||!poisonOk){fprintf(stderr,"Map5 graph edge stale k%d input%d tick%u->%u poison%d pose%d:%d,%d,d%d; replan with live creatures\n",k,inputResult,t,s->world.gameTick,poisonOk,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction);return 0;}
 return 1;
#undef M5A_NODE
#undef M5A_MAP
#undef M5A_X
#undef M5A_Y
#undef M5A_D
}
static int dm1m5_any_route_one(M11_GameViewState *s,int gx,int gy,int gd,int execute)
{
 /* Prefer a route avoiding all current group owners. If no such route exists,
  * keep the structural route so the existing adjacent combat can clear it. */
 if(dm1m5_any_route_mode(s,gx,gy,gd,0,2))
  return dm1m5_any_route_mode(s,gx,gy,gd,execute,2);
 if(dm1m5_any_route_mode(s,gx,gy,gd,0,1))
  return dm1m5_any_route_mode(s,gx,gy,gd,execute,1);
 return dm1m5_any_route_mode(s,gx,gy,gd,execute,0);
}
static int dm1m5_live_blocker_step(M11_GameViewState *s,unsigned char *fb,int goalX,int goalY)
{
 static unsigned char fireballTried[256];
 static unsigned char evasiveTried[256];
 int map=s->world.party.mapIndex,px=s->world.party.mapX,py=s->world.party.mapY;
 static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
 M5D_REQUIRE(dm1iron_party_alive(s),"the original party remains alive before another source combat action");
 for(int direction=0;direction<4;direction++){int x=px+dx[direction],y=py+dy[direction];if(x<0||y<0||x>=32||y>=32)continue;int gi=dm1m4_group(s,map,x,y);if(gi>=0&&gi<s->world.things->groupCount&&s->world.things->groups[gi].health[0]){
  if(map==5){static const int moves[4]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT};static const M12_MenuInput commands[4]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT};int currentDistance=abs(goalX-px)+abs(goalY-py),best=-1,bestGoal=currentDistance+3,bestSeparation=1;int finalX=-1,finalY=-1,finalDirection=-1;
   for(int k=0;k<4;k++){struct MovementResult_Compat edge;struct PartyState_Compat projected=s->world.party;if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&projected,moves[k],&edge)||edge.newMapIndex!=5)continue;unsigned char tile=s->world.dungeon->tiles[5].squareData[edge.newMapX*s->world.dungeon->maps[5].height+edge.newMapY];int element=(tile>>5)&7;if(dm1m4_group(s,5,edge.newMapX,edge.newMapY)>=0||element==DUNGEON_ELEMENT_STAIRS||(element==DUNGEON_ELEMENT_PIT&&(tile&8)&&!(tile&1)))continue;projected.mapX=edge.newMapX;projected.mapY=edge.newMapY;projected.direction=edge.newDirection;struct PostMoveResolution_Compat post;if(!F0704_MOVEMENT_ResolvePostMoveEnvironment_Compat(s->world.dungeon,s->world.things,&projected,s->world.gameTick,&post)||post.finalMapIndex!=5||dm1m4_group(s,5,post.finalMapX,post.finalMapY)>=0)continue;int distance=abs(goalX-post.finalMapX)+abs(goalY-post.finalMapY),separation=abs(x-post.finalMapX)+abs(y-post.finalMapY);if(distance>currentDistance+2||separation<bestSeparation||(separation==bestSeparation&&distance>=bestGoal))continue;best=k;bestGoal=distance;bestSeparation=separation;finalX=post.finalMapX;finalY=post.finalMapY;finalDirection=post.finalDirection;}
   if(best>=0&&!evasiveTried[gi]){uint32_t t=s->world.gameTick;M5D_REQUIRE(M11_GameView_HandleInput(s,commands[best])!=M11_GAME_INPUT_IGNORED&&s->world.gameTick==t+1&&pose(s,5,finalX,finalY,finalDirection)&&dm1wt_poison(s),"ordinary free movement disengages once from the adjacent blocker before route re-planning");evasiveTried[gi]=1;fprintf(stderr,"Map5 actual evasive move from%d,%d to%d,%d target%d,%d blocker%d,%d GT%u\n",px,py,finalX,finalY,goalX,goalY,x,y,t);return 1;}}
  if(s->world.party.direction!=direction){M5D_REQUIRE(dm1cavern_face(s,direction)&&dm1wt_poison(s),"ordinary turns face the live group before a real attack");return 1;}
  if(map==5)for(int caster=0;caster<3;caster++)if(caster!=1&&!(fireballTried[gi]&(1u<<caster))&&s->world.party.champions[caster].mana.current>=13&&!s->actionDisabledTicks[caster]&&M11_GameView_GetSkillLevel(s,caster,16)>=4){unsigned mana=s->world.party.champions[caster].mana.current;M5D_REQUIRE(dm1copper_fireball_for_caster_after_ticks(s,fb,caster,0),"a genuine paid Fireball uses a live caster, rune UI and source projectile against the corridor blocker");if(dm1copper_last_cast_created||s->world.party.champions[caster].mana.current<mana)fireballTried[gi]|=(unsigned char)(1u<<caster);if(dm1copper_last_cast_created){fprintf(stderr,"Map5 actual Fireball caster%d group%d mana%u GT%u\n",caster,gi,s->world.party.champions[caster].mana.current,s->world.gameTick);return 1;}fprintf(stderr,"Map5 Fireball attempt caster%d group%d mana%u->%u noProjectile%d GT%u\n",caster,gi,mana,s->world.party.champions[caster].mana.current,!dm1copper_last_cast_created,s->world.gameTick);}
  if(map==5&&s->world.party.champions[1].hp.current>0){
   if(s->actionDisabledTicks[1]){M5D_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"IAIDO's genuine attack cooldown expires while the native group remains live");return 1;}
   int ax,ay,aw,ah;unsigned char actions[3];
   M5D_REQUIRE(dm1iron_actor_can_reach(s)&&M11_GameView_GetV1ActionIconCellZone(1,&ax,&ay,&aw,&ah)&&dm1heal_click(s,fb,ax+aw/2,ay+ah/2)&&M11_GameView_GetActingChampionOrdinal(s)==2&&M11_GameView_GetActingActionIndices(s,actions),"ordinary IAIDO Katana UI opens actual attack rows against the adjacent blocker");
   int row=-1,selected=-1,bestDamage=-1,bestHit=-1;
   int bestStamina=INT_MAX;
   for(int a=0;a<3&&actions[a]!=0xff;a++){int action=actions[a];if(!dm1_v1_action_is_melee_contact_f0407_pc34(action))continue;int damage=dm1_v1_graphic560_action_damage_factor_get_pc34(action),hit=dm1_v1_graphic560_action_hit_probability_get_pc34(action),stamina=dm1_v1_graphic560_action_stamina_get_pc34(action);if(damage<=0||hit<0||stamina<0)continue;if(row<0||damage*(bestStamina+1)>bestDamage*(stamina+1)||(damage*(bestStamina+1)==bestDamage*(stamina+1)&&hit>bestHit)){row=a;selected=action;bestDamage=damage;bestHit=hit;bestStamina=stamina;}}
   M5D_REQUIRE(row>=0&&M11_GameView_GetV1ActionMenuRowZone(row,&ax,&ay,&aw,&ah),"the real Katana offers a source F0407 melee action, scored by G0492 damage per G0494 stamina");
   uint32_t attackTick=s->world.gameTick;uint64_t cursor=s->world.dm1RuntimeEventSequence;unsigned before=s->world.things->groups[gi].health[0];
   int clicked=dm1heal_click(s,fb,ax+aw/2,ay+ah/2);fprintf(stderr,"Map5 Katana menu target%d party%d,%d,d%d group%d,%d actorDir%d action%d rows[%u,%u,%u] click%d GT%u->%u disabled%d\n",gi,px,py,s->world.party.direction,x,y,s->world.party.champions[1].direction,selected,actions[0],actions[1],actions[2],clicked,attackTick,s->world.gameTick,s->actionDisabledTicks[1]);
   M5D_REQUIRE(clicked&&s->actionDisabledTicks[1]>0&&dm1wt_poison(s),"the ordinary Katana row enters genuine source cooldown against the live blocker");
   DM1RuntimeEventReceipt_Compat receipts[DM1_RUNTIME_EVENT_RECEIPT_CAPACITY];uint64_t since=cursor,dropped=0;size_t count=DM1_RuntimeEventReceiptsSince_Compat(&s->world,&since,receipts,DM1_RUNTIME_EVENT_RECEIPT_CAPACITY,&dropped);int matched=0;
   for(size_t ri=0;ri<count;ri++)if(receipts[ri].kind==DM1_RUNTIME_EVENT_PLAYER_ATTACK&&receipts[ri].sequence>cursor&&receipts[ri].groupIndex==gi){fprintf(stderr,"Map5 actual Katana action%d target%d damage%d HP%d->%d outcome%d\n",selected,gi,receipts[ri].damage,receipts[ri].hpBefore,receipts[ri].hpAfter,receipts[ri].outcome);matched++;}
   fprintf(stderr,"Map5 Katana action%d target%d factors damage%d hit%d stamina%d groupHP%u->%u receipts%d tick%u->%u dropped%llu\n",selected,gi,bestDamage,bestHit,bestStamina,before,s->world.things->groups[gi].health[0],matched,attackTick,s->world.gameTick,(unsigned long long)dropped);
   M5D_REQUIRE(matched>0,"native combat emitted a source player-attack receipt for the exact corridor group");return 1;
  }
 }}
 return M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s);
}
static int dm1m5_walk(M11_GameViewState *s,unsigned char *fb,int x,int y,int d)
{
 for(int n=0;n<512&&!pose(s,5,x,y,d);n++){
  M5D_REQUIRE(dm1cavern_wait_step_gate(s)&&dm1wt_poison(s),"actual action and poison gates expire before a fresh map5 route search");
  if((s->world.party.mapIndex==4||s->world.party.mapIndex==5)&&dm1m5_any_route_one(s,x,y,d,0)){if(dm1m5_any_route_one(s,x,y,d,1))continue;M5D_REQUIRE(dm1m5_live_blocker_step(s,fb,x,y),"a real adjacent attack or source tick resolves a moving group between route planning and input");continue;}
  if(s->world.party.mapIndex==4){M5D_REQUIRE(dm1m4_walk(s,4,6,25,3),"live map4 combat and native navigation return to the southwest stairs");M5D_REQUIRE(dm1m4_stairs(s,5,6,20,3),"natural map4 south stair returns to map5");continue;}
  if(dm1m5_route_one(s,x,y,d,0)){M5D_REQUIRE(dm1m5_route_one(s,x,y,d,1),"one actual edge advances the re-planned native map5 route");if(n%25==0)fprintf(stderr,"Map5 descent routing n%d at%d,%d\n",n,s->world.party.mapX,s->world.party.mapY);continue;}
  fprintf(stderr,"Map5 descent: no cold route at%d,%d,d%d; requesting live route/combat\n",s->world.party.mapX,s->world.party.mapY,s->world.party.direction);
  M5D_REQUIRE(dm1m5_live_blocker_step(s,fb,x,y),"a real adjacent attack or source tick opens a fresh route opportunity");
 }
 fprintf(stderr,"Map5 descent: walk ended pose%d at%d,%d,d%d target%d,%d,d%d\n",pose(s,5,x,y,d),s->world.party.mapX,s->world.party.mapY,s->world.party.direction,x,y,d);
 return pose(s,5,x,y,d);
}
static int dm1_pc34_map5_descend_real(M11_GameViewState *s,unsigned char *fb)
{
 M5D_REQUIRE(pose(s,5,17,6,0)&&dm1wt_poison(s),"resume the natural Corn endpoint with source state unchanged");
 M5D_REQUIRE(dm1sg_settle_at(s,fb,17,6,0),"the actual Solid puzzle's queued movement resolves at the Corn checkpoint before inventory input");
 if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")&&s->world.party.champions[0].hp.current<24){
  unsigned hp=s->world.party.champions[0].hp.current;
  M5D_REQUIRE(dm1sg_brew_vi(s,fb)&&dm1cavern_drink_ready_vi(s,fb,0)&&
   s->world.party.champions[0].hp.current>hp&&dm1wt_poison(s),
   "actual paid Vi heals wounded CHANI before the exposed western stair corridor");
 }
 if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")&&s->world.party.champions[1].mana.current>=4&&
    s->world.party.champions[1].hp.current<s->world.party.champions[1].hp.maximum/2){
  unsigned hp=s->world.party.champions[1].hp.current;
  M5D_REQUIRE(dm1sg_brew_vi(s,fb)&&dm1cavern_drink_ready_vi(s,fb,1)&&
   s->world.party.champions[1].hp.current>hp&&dm1wt_poison(s),
   "a second genuine paid Vi restores the fighter before the exposed corridor");
 }


 if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")&&M11_GameView_GetSkillLevel(s,0,16)>=4&&
    s->world.party.champions[0].mana.current<13){
  unsigned char *door=&s->world.dungeon->tiles[5].squareData[17*s->world.dungeon->maps[5].height+7];
  M5D_REQUIRE(pose(s,5,17,6,0)&&(*door&7)==0&&s->world.things->doors[123].button&&
   dm1cavern_face(s,2)&&dm1heal_click(s,fb,167,81),
   "the real Door123 button closes the Corn room before bounded native rest");
  for(int n=0;n<64&&(*door&7)!=4;n++)
   M5D_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"the actual Corn door closes");
  M5D_REQUIRE((*door&7)==4&&M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&s->resting,
   "ordinary REST begins behind the closed original Door123");
  for(int n=0;n<512&&s->world.party.champions[0].mana.current<13&&
      s->world.party.champions[0].hp.current>=24&&s->world.party.champions[1].hp.current>=40&&
      s->world.party.champions[2].hp.current>=24;n++)
   M5D_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),
    "real closed-room recovery keeps native needs and hostile phases live");
  if(s->resting)M5D_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&!s->resting,
   "ordinary wake ends bounded recovery");
  fprintf(stderr,"Map5 actual closed-room recovery CHANI mana%u GT%u\n",
   s->world.party.champions[0].mana.current,s->world.gameTick);
  for(int dose=0;dose<2&&s->world.party.champions[1].mana.current>=4;dose++){
   int recipient=s->world.party.champions[0].hp.current<s->world.party.champions[0].hp.maximum/2?0:
    s->world.party.champions[2].hp.current<s->world.party.champions[2].hp.maximum/2?2:-1;
   if(recipient<0)break;
   unsigned hp=s->world.party.champions[recipient].hp.current;
   M5D_REQUIRE(dm1sg_brew_vi(s,fb)&&dm1cavern_drink_ready_vi(s,fb,recipient)&&
    s->world.party.champions[recipient].hp.current>hp&&dm1wt_poison(s),
    "real closed-room paid Vi restores the wounded front line before departure");
  }

  M5D_REQUIRE(dm1heal_click(s,fb,167,81),"the actual Door123 button reopens the Corn room");
  for(int n=0;n<64&&(*door&7);n++)
   M5D_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"the original door opens before departure");
  M5D_REQUIRE((*door&7)==0&&dm1cavern_face(s,0),"ordinary turn faces the original exit");
 }
 M5D_REQUIRE(dm1m5_protect_formation(s,fb),"real F0070 formation moves WUUF to the rear before the exposed corridor");
 const struct DungeonMapDesc_Compat *map=&s->world.dungeon->maps[5];int stairX=-1,stairY=-1,ax=-1,ay=-1,ad=-1,best=INT_MAX;
 static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
 for(int x=0;x<map->width;x++)for(int y=0;y<map->height;y++){
  unsigned char tile=s->world.dungeon->tiles[5].squareData[x*map->height+y];if(((tile>>5)&7)!=DUNGEON_ELEMENT_STAIRS)continue;
  struct PartyState_Compat on=s->world.party;struct StairsTransitionResult_Compat stairs;on.mapX=x;on.mapY=y;
  if(!F0705_MOVEMENT_ResolveStairsTransition_Compat(s->world.dungeon,&on,&stairs)||!stairs.transitioned||stairs.stairUp||stairs.toMapIndex!=6)continue;
  for(int d=0;d<4;d++){
   int px=x-dx[d],py=y-dy[d];if(px<0||py<0||px>=map->width||py>=map->height)continue;
   struct PartyState_Compat p=s->world.party;p.mapX=px;p.mapY=py;p.direction=d;struct MovementResult_Compat edge;
   int moved=F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&p,MOVE_FORWARD,&edge);if(x==25&&y==25)fprintf(stderr,"Map5 stair probe d%d from%d,%d tile%02x moved%d result%d to%d,%d,map%d\n",d,px,py,s->world.dungeon->tiles[5].squareData[px*map->height+py],moved,edge.resultCode,edge.newMapX,edge.newMapY,edge.newMapIndex);if(!moved||edge.newMapIndex!=5||edge.newMapX!=x||edge.newMapY!=y)continue;
   if(!dm1m5_any_route_one(s,px,py,d,0))continue;
   int distance=abs(px-s->world.party.mapX)+abs(py-s->world.party.mapY);if(distance<best){best=distance;stairX=x;stairY=y;ax=px;ay=py;ad=d;}
  }
 }
 for(int ti=0;ti<s->world.things->teleporterCount;ti++){const struct DungeonTeleporter_Compat *tp=&s->world.things->teleporters[ti];int sx=-1,sy=-1;for(int xx=0;xx<map->width&&sx<0;xx++)for(int yy=0;yy<map->height;yy++)if(chain_has(s,5,xx,yy,(unsigned short)(0x0400|ti))){sx=xx;sy=yy;break;}if(sx>=0){fprintf(stderr,"Map5 TP%d at%d,%d active%d flagscope%d toMap%d:%d,%d rot%d abs%d audible%d\n",ti,sx,sy,(s->world.dungeon->tiles[5].squareData[sx*map->height+sy]&8)!=0,tp->scope,tp->targetMapIndex,tp->targetMapX,tp->targetMapY,tp->rotation,tp->absoluteRotation,tp->audible);}}
 fprintf(stderr,"Map5 descent candidate stair%d,%d approach%d,%d,d%d reach%d\n",stairX,stairY,ax,ay,ad,stairX>=0);M5D_REQUIRE(stairX>=0,"loaded PC34 F0154/F0155 data identifies a reachable real down stair to map6");
 if(!dm1m5_walk(s,fb,ax,ay,ad)){fprintf(stderr,"Map5 descent: FAILED approach target%d,%d,d%d stair%d,%d at party%d,%d,d%d GT%u\n",ax,ay,ad,stairX,stairY,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);return 0;}
 /* Finish actual GAMELOOP movement gates before the command receipt.
  * Recompute F0702/F0705 and formation only from this reached boundary. */
 uint32_t gateBefore=s->world.gameTick;
 unsigned moveGateBefore=s->dm1V1MovementPipeline.disabledMovementTicks;
 unsigned projectileGateBefore=s->dm1V1MovementPipeline.projectileDisabledMovementTicks;
 int gateReady=dm1cavern_wait_step_gate(s);
 fprintf(stderr,"Map5 actual stair gate T%u->%u movement%u->%u projectile%u->%u ready%d party%d:%d,%d,d%d\n",
  gateBefore,s->world.gameTick,moveGateBefore,(unsigned)s->dm1V1MovementPipeline.disabledMovementTicks,
  projectileGateBefore,(unsigned)s->dm1V1MovementPipeline.projectileDisabledMovementTicks,gateReady,
  s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction);
 M5D_REQUIRE(gateReady&&dm1wt_poison(s),"actual final movement gates and native party status settle before a fresh stair command preview");
 struct MovementResult_Compat edge;struct PartyState_Compat p=s->world.party;struct StairsTransitionResult_Compat stairs;
 M5D_REQUIRE(F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&p,MOVE_FORWARD,&edge)&&edge.newMapIndex==5&&edge.newMapX==stairX&&edge.newMapY==stairY,"actual final stair edge matches the original map tile");
 p.mapX=edge.newMapX;p.mapY=edge.newMapY;p.direction=edge.newDirection;
 M5D_REQUIRE(F0705_MOVEMENT_ResolveStairsTransition_Compat(s->world.dungeon,&p,&stairs)&&stairs.transitioned&&!stairs.stairUp&&stairs.fromMapIndex==5&&stairs.toMapIndex==6,"source F0154/F0155 resolves this real staircase downward to map6");
 unsigned char cells[3],directions[3];int delta=(stairs.newDirection+4-s->world.party.direction)&3;for(int h=0;h<3;h++){cells[h]=s->world.party.champions[h].cell;directions[h]=s->world.party.champions[h].direction;}
 uint32_t tick=s->world.gameTick;
 int stairInput=M11_GameView_HandleInput(s,M12_MENU_INPUT_UP);
 fprintf(stderr,"Map5 actual stair command T%u->%u input%d ignored%d expectedMap6:%d,%d,d%d actualMap%d:%d,%d,d%d partyMapIndex%d expected6 newPartyMapIndex%d expected-1 moveGate%u projectileGate%u\n",
  tick,s->world.gameTick,stairInput,M11_GAME_INPUT_IGNORED,stairs.newMapX,stairs.newMapY,stairs.newDirection,
  s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,
  s->world.partyMapIndex,s->world.newPartyMapIndex,(unsigned)s->dm1V1MovementPipeline.disabledMovementTicks,
  (unsigned)s->dm1V1MovementPipeline.projectileDisabledMovementTicks);
 M5D_REQUIRE(stairInput!=M11_GAME_INPUT_IGNORED&&pose(s,6,stairs.newMapX,stairs.newMapY,stairs.newDirection)&&s->world.gameTick==tick+1&&s->world.partyMapIndex==6&&s->world.newPartyMapIndex==-1&&dm1wt_poison(s),"ordinary stair input performs the genuine F0364/F0003 map6 handoff");
 for(int h=0;h<3;h++)M5D_REQUIRE(s->world.party.champions[h].cell==((cells[h]+delta)&3)&&s->world.party.champions[h].direction==((directions[h]+delta)&3),"native stairs handoff rotates every actual champion cell and direction");
 int groups=0;for(int gi=0;gi<s->world.things->groupCount;gi++)if(s->world.things->groups[gi].health[0]){int gx,gy;unsigned gc;if(locate_group(s,gi,&gx,&gy,&gc)==6){const unsigned char *raw=s->world.things->rawThingData[4]+gi*16;M5D_REQUIRE(dm1cavern_owners(s,(unsigned short)(0x1000|gi))==1&&s->world.things->groups[gi].count==((dm1topaz_word(raw+14)>>5)&3),"each initially live map6 creature retains one raw/typed/physical source owner");groups++;}}
 fprintf(stderr,"Map6 actual native arrival %d,%d,d%d GT%u initialLiveGroups%d\n",s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,groups);
 M5D_REQUIRE(groups>0,"the original map6 arrival preserves live native creature groups");
 if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")){
  unsigned hp=s->world.party.champions[1].hp.current,mana=s->world.party.champions[1].mana.current;uint32_t healTick=s->world.gameTick;
  fprintf(stderr,"Map6 actual emergency Vi decision HP%u mana%u food%d stamina%u groupCount%d GT%u\n",hp,mana,s->world.party.champions[1].food,s->world.party.champions[1].stamina.current,groups,healTick);
  if(hp>0&&hp<s->world.party.champions[1].hp.maximum/3&&mana>=4){
   M5D_REQUIRE(dm1prisoner_emergency_iaido_vi(s,fb,UINT32_MAX)&&dm1cavern_drink_ready_vi(s,fb,1)&&s->world.party.champions[1].hp.current>hp&&s->world.things->potions[21].type==20&&dm1cavern_owners(s,0x2015)==1&&dm1wt_poison(s),"genuine map6 emergency Vi pays IAIDO mana, original flask and public mouth input before starvation ticks");
   fprintf(stderr,"Map6 actual paid Vi IAIDO HP%u->%u mana%u->%u T%u->%u\n",hp,s->world.party.champions[1].hp.current,mana,s->world.party.champions[1].mana.current,healTick,s->world.gameTick);
  }
 }
 return 1;
}
#undef M5D_REQUIRE
#endif
