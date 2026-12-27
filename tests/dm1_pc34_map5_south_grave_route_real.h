/* Natural southern grave after the northern Iron checkpoint.
 * Actual Thing cells select wall170 from19,20W and wall169 from20,23N;
 * their separate actuator cells0/1 toggle AND166 to match reference0.
 * F0248/F0272 owns its C07SET20,21 output before real Iron282E pickup.
 * Eye43 remains a genuinely moving live group; no Eye kill is claimed. */
#ifndef DM1_PC34_MAP5_SOUTH_GRAVE_ROUTE_REAL_H
#define DM1_PC34_MAP5_SOUTH_GRAVE_ROUTE_REAL_H
#include <limits.h>
#include "firestaff/dm1/v1/G0492_pc34_compat.h"
#include "firestaff/dm1/v1/G0493_pc34_compat.h"
#define SG_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"South grave: %s map%d:%d,%d,d%d GT%u HP%u/%u/%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);dm1m4_frontier(s);return 0;}}while(0)
#include "dm1_pc34_map5_south_grave_return_real.h"
#include "dm1_pc34_map5_south_grave_recovery_real.h"
static int dm1sg_wait_route(M11_GameViewState *s,unsigned char *fb,int gx,int gy,int gd);
static int dm1sg_button_approach(M11_GameViewState *s,unsigned char *fb,int gx,int gy,int gd)
{
 static const int ring[8][2]={{17,21},{18,21},{19,21},{19,22},{19,23},{18,23},{17,23},{17,22}};int direction=1;
 for(int decision=0;decision<64&&!pose(s,5,gx,gy,gd);decision++){
  SG_REQUIRE(dm1cavern_wait_step_gate(s)&&dm1wt_poison(s),"real ring movement gates precede every fresh live-Eye replan");
  if(dm1rr_one(s,gx,gy,gd,0)){SG_REQUIRE(dm1rr_one(s,gx,gy,gd,1),"actual now-free required button approach advances one real edge");continue;}
  int at=-1;for(int k=0;k<8;k++)if(s->world.party.mapX==ring[k][0]&&s->world.party.mapY==ring[k][1])at=k;
  if(at<0){
   int nearest=-1,distance=INT_MAX;
   for(int k=0;k<8;k++)if(dm1m4_group(s,5,ring[k][0],ring[k][1])<0&&dm1rr_one(s,ring[k][0],ring[k][1],s->world.party.direction,0)){
    int dx=s->world.party.mapX-ring[k][0],dy=s->world.party.mapY-ring[k][1];if(dx<0)dx=-dx;if(dy<0)dy=-dy;
    if(dx+dy<distance){nearest=k;distance=dx+dy;}
   }
   if(nearest>=0){SG_REQUIRE(dm1rr_walk(s,ring[nearest][0],ring[nearest][1],s->world.party.direction),"ordinary C04-aware movement reaches the nearest actual empty lure-ring square");continue;}
   int staged=0;for(int k=0;k<8&&!staged;k++)if(dm1m4_group(s,5,ring[k][0],ring[k][1])<0){
    fprintf(stderr,"South ring blocked direct path; fresh F0702 group-aware staging toward %d,%d GT%u\n",ring[k][0],ring[k][1],s->world.gameTick);
    staged=dm1sg_wait_route(s,fb,ring[k][0],ring[k][1],s->world.party.direction);
   }
   SG_REQUIRE(staged,"actual empty southern ring square is reachable after a bounded native-group-aware replan");continue;
  }
  int next=(at+direction+8)%8;
  if(dm1m4_group(s,5,ring[next][0],ring[next][1])>=0){direction=-direction;next=(at+direction+8)%8;}
  SG_REQUIRE(dm1m4_group(s,5,ring[next][0],ring[next][1])<0&&dm1rr_one(s,ring[next][0],ring[next][1],gd,1),"only a current empty source corridor creates a finite genuine lure; no Eye pose is installed");
 }
 return pose(s,5,gx,gy,gd);
}
static int dm1sg_iaido_front(M11_GameViewState *s,unsigned char *fb)
{
 const int targets[3]={3,1,0},order[3]={1,0,2};
 for(int step=0;step<3;step++){
  int hero=order[step],source=(s->world.party.champions[hero].cell+4-s->world.party.direction)&3,target=targets[hero];if(source==target)continue;
  CsbV1F0070ChampionFormationStatePc34 projected;CsbV1F0070ChampionFormationReceiptPc34 receipt;
  memset(&projected,0,sizeof(projected));projected.champion_count=s->world.party.championCount;projected.party_direction=s->world.party.direction;
  for(int h=0;h<3;h++){projected.cell[h]=s->world.party.champions[h].cell;projected.direction[h]=s->world.party.champions[h].direction;}
  SG_REQUIRE(csb_v1_f0070_champion_formation_click_pc34(&projected,source,&receipt)&&receipt.picked_up&&csb_v1_f0070_champion_formation_click_pc34(&projected,target,&receipt)&&receipt.released,"source F0070 predicts this genuine protective formation move");
  int sx,sy,sw,sh,tx,ty,tw,th;SG_REQUIRE(M11_GameView_GetV1ChampionIconZone(source,&sx,&sy,&sw,&sh)&&M11_GameView_GetV1ChampionIconZone(target,&tx,&ty,&tw,&th),"real F0070 exposes visible source and target champion icons");
  (void)M11_GameView_HandlePointerMove(s,sx+sw/2,sy+sh/2);
  if(M11_GameView_UsesDm1SourceCommandQueue(s))for(int guard=0;guard<64&&s->dm1V1MovementPipeline.commandQueue.count;guard++)(void)M11_GameView_PollDm1SourceCommands(s);
  M11_GameView_Draw(s,fb,320,200);uint32_t tick=s->world.gameTick,rng=s->world.masterRng.seed;
  unsigned short held=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
  int down=held==THING_NONE?M11_GameView_HandlePointerButton(s,sx+sw/2,sy+sh/2,M11_DM1_MOUSE_MASK_LEFT):M11_GAME_INPUT_IGNORED;
  int picked=s->dm1HeldChampionIconOrdinal==(unsigned)source+1;
  int moved=picked?M11_GameView_HandlePointerMove(s,tx+tw/2,ty+th/2):M11_GAME_INPUT_IGNORED;
  int released=moved!=M11_GAME_INPUT_IGNORED?M11_GameView_HandlePointerButtonRelease(s,tx+tw/2,ty+th/2,M11_DM1_MOUSE_MASK_LEFT):M11_GAME_INPUT_IGNORED;
  if(held!=THING_NONE||down==M11_GAME_INPUT_IGNORED||!picked||moved==M11_GAME_INPUT_IGNORED||released==M11_GAME_INPUT_IGNORED)fprintf(stderr,"South F0070 drag step%d hero%d %d->%d held%04x down%d picked%d ordinal%u move%d release%d ticks%u/%u panel%d bound%d:event%d pointer%d:%d\n",step,hero,source,target,held,down,picked,s->dm1HeldChampionIconOrdinal,moved,released,tick,s->world.gameTick,s->inventoryPanelActive,s->dm1SourceMouseBound.active,s->dm1SourceMouseBound.event,s->pointerX,s->pointerY);
  SG_REQUIRE(held==THING_NONE&&down!=M11_GAME_INPUT_IGNORED&&picked&&moved!=M11_GAME_INPUT_IGNORED&&released!=M11_GAME_INPUT_IGNORED&&s->dm1HeldChampionIconOrdinal==0,"ordinary pointer input applies the actual protective F0070 drag");
  for(int h=0;h<3;h++)SG_REQUIRE(s->world.party.champions[h].cell==projected.cell[h]&&s->world.party.champions[h].direction==projected.direction[h],"native formation state matches independent F0070 prediction");
  SG_REQUIRE(s->world.gameTick==tick&&s->world.masterRng.seed==rng,"the real formation transfer preserves dungeon time and RNG");(void)M11_GameView_HandlePointerMove(s,225,32);
 }
 SG_REQUIRE(((s->world.party.champions[1].cell+4-s->world.party.direction)&3)==1&&((s->world.party.champions[0].cell+4-s->world.party.direction)&3)==3,"actual IAIDO occupies the front cell and the injured leader remains at the back");return 1;
}
static int dm1sg_attack_adjacent_group(M11_GameViewState *s,unsigned char *fb,int gi)
{
 struct DungeonGroup_Compat *g=&s->world.things->groups[gi];int x=-1,y=-1;unsigned cells;
 SG_REQUIRE(g->health[0]&&locate_group(s,gi,&x,&y,&cells)==5&&abs(x-s->world.party.mapX)+abs(y-s->world.party.mapY)==1,"the blocked map5 route has a genuinely adjacent live native group");
 int direction=x>s->world.party.mapX?1:x<s->world.party.mapX?3:y>s->world.party.mapY?2:0;
 if(s->world.party.direction!=direction||s->world.party.champions[1].direction!=direction){SG_REQUIRE(dm1cavern_face(s,direction)&&dm1wt_poison(s),"ordinary turn faces IAIDO toward the actual adjacent group");return 1;}
 int caster=-1;if(g->creatureType==CREATURE_TYPE_WIZARD_EYE)for(int h=0;h<3;h++)if(s->world.party.champions[h].mana.current>=11&&!s->actionDisabledTicks[h]&&(caster<0||M11_GameView_GetSkillLevel(s,h,19)>M11_GameView_GetSkillLevel(s,caster,19)))caster=h;
 if(caster>=0){unsigned before=g->health[0];SG_REQUIRE(dm1des_ven_cast_for_caster(s,fb,caster),"ordinary rune UI attempts real paid Des Ven at the material Wizard Eye");
  if(dm1des_ven_last_cast_created){int pi=dm1des_ven_last_cast_projectile;for(int wait=0;wait<64&&s->world.projectiles.entries[pi].reserved3;wait++)SG_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"native C14 advances toward the real adjacent Eye while its AI remains active");
   fprintf(stderr,"South actual Des Ven caster%d WizardEye%d HP%u->%u mana%u GT%u\n",caster,gi,before,g->health[0],s->world.party.champions[caster].mana.current,s->world.gameTick);
   SG_REQUIRE(g->health[0]<before||!g->health[0],"actual native Des Ven C14 collides with and damages the adjacent Wizard Eye");return 1;}
  SG_REQUIRE(dm1wt_poison(s),"a genuine failed cast leaves native creatures and status chains live before fallback");return 1;
 }
 if(gi==43)for(int pi=0;pi<PROJECTILE_LIST_CAPACITY;pi++){
  const struct ProjectileInstance_Compat *p=&s->world.projectiles.entries[pi];int px=s->world.party.mapX,py=s->world.party.mapY;
  if(!p->reserved3||p->mapIndex!=5||p->ownerKind!=PROJECTILE_OWNER_CREATURE||p->ownerIndex!=43||p->projectileSubtype!=PROJECTILE_SUBTYPE_LIGHTNING_BOLT)continue;
  int incoming=(p->direction==0&&p->mapX==px&&py<p->mapY)||(p->direction==1&&p->mapY==py&&px>p->mapX)||(p->direction==2&&p->mapX==px&&py>p->mapY)||(p->direction==3&&p->mapY==py&&px<p->mapX);
  if(!incoming||abs(px-p->mapX)+abs(py-p->mapY)>2)continue;
  int sourceX=p->mapX,sourceY=p->mapY,sourceDirection=p->direction;
  static const int moves[2]={MOVE_RIGHT,MOVE_LEFT};static const M12_MenuInput inputs[2]={M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_STRAFE_LEFT};int escaped=0;
  for(int side=0;side<2&&!escaped;side++){struct MovementResult_Compat edge;memset(&edge,0,sizeof(edge));
   if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&s->world.party,moves[side],&edge)||edge.newMapIndex!=5||dm1m4_group(s,5,edge.newMapX,edge.newMapY)>=0)continue;
   if((p->direction&1)?edge.newMapY==p->mapY:edge.newMapX==p->mapX)continue;
   escaped=M11_GameView_HandleInput(s,inputs[side])!=M11_GAME_INPUT_IGNORED&&pose(s,5,edge.newMapX,edge.newMapY,edge.newDirection)&&dm1wt_poison(s);
  }
  SG_REQUIRE(escaped&&s->world.party.champions[0].hp.current>=24&&s->world.party.champions[1].hp.current>=40&&s->world.party.champions[2].hp.current>=24,"an ordinary projected strafe avoids the live Eye lightning lane while preserving the original HP floor");
  fprintf(stderr,"South Eye C14 lightning dodge slot%d from%d,%d dir%d party%d,%d GT%u HP%u/%u/%u\n",pi,sourceX,sourceY,sourceDirection,s->world.party.mapX,s->world.party.mapY,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 1;
 }
 if(s->actionDisabledTicks[1]){SG_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s)&&s->world.party.champions[0].hp.current>=24&&s->world.party.champions[1].hp.current>=40&&s->world.party.champions[2].hp.current>=24,"ordinary native action cooldown preserves the original HP floor before another Katana strike");return 1;}
 if(gi==43&&s->world.party.champions[1].stamina.current<33){
  SG_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s)&&s->world.party.champions[0].hp.current>=24&&s->world.party.champions[1].hp.current>=40&&s->world.party.champions[2].hp.current>=24,"ordinary native recovery preserves enough fighter stamina for a paid Katana action without crossing the original HP floor");return 1;
 }
 SG_REQUIRE(dm1iron_actor_can_reach(s),"the actual IAIDO/Katana front cell can reach the adjacent Wizard Eye");
 int ix,iy,iw,ih;unsigned char actions[3];
 SG_REQUIRE(M11_GameView_GetV1ActionIconCellZone(1,&ix,&iy,&iw,&ih)&&dm1heal_click(s,fb,ix+iw/2,iy+ih/2)&&M11_GameView_GetActingChampionOrdinal(s)==2&&M11_GameView_GetActingActionIndices(s,actions),"ordinary Katana action icon opens IAIDO's actual attack rows");
 int row=-1,selected=0;double best=-1.0;for(int a=0;a<3;a++){int action=actions[a];if(!dm1_v1_action_is_melee_contact_f0407_pc34(action))continue;int factor=dm1_v1_graphic560_action_damage_factor_get_pc34(action),hit=dm1_v1_graphic560_action_hit_probability_get_pc34(action);if(factor<0||hit<0)continue;double expected=factor*(0.25+0.75*(75-hit)/100.0);if(expected>best){best=expected;row=a;selected=action;}}
 SG_REQUIRE(row>=0&&M11_GameView_GetV1ActionMenuRowZone(row,&ix,&iy,&iw,&ih),"the actual Katana exposes a source Slash or Swing action against Wizard Eye");
 unsigned before=g->health[0];uint32_t tick=s->world.gameTick;uint64_t attackCursor=s->world.dm1RuntimeEventSequence;
 SG_REQUIRE(dm1heal_click(s,fb,ix+iw/2,iy+ih/2)&&s->world.gameTick==tick+1&&s->actionDisabledTicks[1]>0&&dm1wt_poison(s),"one real Katana action advances one source tick and preserves the living party");
 DM1RuntimeEventReceipt_Compat receipts[DM1_RUNTIME_EVENT_RECEIPT_CAPACITY];uint64_t since=attackCursor,dropped=0;size_t count=DM1_RuntimeEventReceiptsSince_Compat(&s->world,&since,receipts,DM1_RUNTIME_EVENT_RECEIPT_CAPACITY,&dropped);int actual=0;
 for(size_t ri=0;ri<count;ri++)if(receipts[ri].kind==DM1_RUNTIME_EVENT_PLAYER_ATTACK&&receipts[ri].sequence>attackCursor){const DM1RuntimeEventReceipt_Compat *r=receipts+ri;fprintf(stderr,"South actual attack receipt group%d expected%d damage%d HP%d->%d outcome%d\n",r->groupIndex,gi,r->damage,r->hpBefore,r->hpAfter,r->outcome);actual++;}
 fprintf(stderr,"South actual action%d vs group%d type%d HP%u->%u tick%u->%u receipts%d expectedScore%.2f dropped%llu\n",selected,gi,g->creatureType,before,g->health[0],tick,s->world.gameTick,actual,best,(unsigned long long)dropped);return 1;
}
static int dm1sg_wait_route(M11_GameViewState *s,unsigned char *fb,int gx,int gy,int gd)
{
 static const int moves[4]={MOVE_RIGHT,MOVE_FORWARD,MOVE_LEFT,MOVE_BACKWARD};
 static const M12_MenuInput inputs[4]={M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_DOWN};
 for(int tick=0;tick<(gx==21&&gy==21?512:256);tick++){
  SG_REQUIRE(dm1cavern_wait_step_gate(s)&&dm1wt_poison(s),"the native movement cooldown settles before each fresh southern F0702 projection");
  if(pose(s,5,gx,gy,gd))return 1;
  if(dm1rr_one(s,gx,gy,gd,0)){if(dm1rr_walk(s,gx,gy,gd))return 1;SG_REQUIRE(dm1wt_poison(s),"a changed native obstruction leaves the campaign state live for a fresh route plan");continue;}
  int best=-1,bestDistance=INT_MAX;struct MovementResult_Compat edge,selected;
  for(int k=0;k<4;k++)if(F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&s->world.party,moves[k],&edge)&&edge.newMapIndex==5){
   unsigned char tile=s->world.dungeon->tiles[5].squareData[edge.newMapX*s->world.dungeon->maps[5].height+edge.newMapY];int element=tile>>5;
   if(dm1m4_group(s,5,edge.newMapX,edge.newMapY)>=0||element==DUNGEON_ELEMENT_STAIRS||(element==DUNGEON_ELEMENT_PIT&&(tile&8)&&!(tile&1))||(element==DUNGEON_ELEMENT_TELEPORTER&&(tile&8)))continue;
   int dx=edge.newMapX-gx,dy=edge.newMapY-gy;if(dx<0)dx=-dx;if(dy<0)dy=-dy;
   int currentDistance=abs(s->world.party.mapX-gx)+abs(s->world.party.mapY-gy);
   if(dx+dy<currentDistance&&dx+dy<bestDistance){best=k;bestDistance=dx+dy;selected=edge;}
  }
  if(best<0){
   int fought=0;
   for(int gi=0;gi<s->world.things->groupCount&&!fought;gi++)if(s->world.things->groups[gi].health[0]){int x=-1,y=-1;unsigned cells;
    if(locate_group(s,gi,&x,&y,&cells)==5&&abs(x-s->world.party.mapX)+abs(y-s->world.party.mapY)==1){SG_REQUIRE(dm1sg_attack_adjacent_group(s,fb,gi),"a genuine adjacent native blocker is handled through ordinary input");fought=1;}
   }
   if(fought)continue;
   SG_REQUIRE(dm1wt_poison(s)&&M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"native route obstruction remains live while a bounded ordinary phase advances");continue;
  }
  SG_REQUIRE(dm1wt_poison(s)&&M11_GameView_HandleInput(s,inputs[best])!=M11_GAME_INPUT_IGNORED&&pose(s,5,selected.newMapX,selected.newMapY,selected.newDirection)&&dm1wt_poison(s),"one legal ordinary sidestep gives the live Eye a real pursuit opportunity before the route is recalculated");
 }
 return 0;
}

static int dm1sg_settle_at(M11_GameViewState *s,unsigned char *fb,int gx,int gy,int gd)
{
 for(int guard=0;guard<32;guard++){
  if(s->dm1V1MovementPipeline.commandQueue.count){
   uint32_t before=s->world.gameTick;(void)M11_GameView_AdvanceIdleTick(s);
   SG_REQUIRE(s->world.gameTick==before+1&&dm1wt_poison(s),
    "ordinary source WAIT advances one genuine tick while resolving queued movement before another mouse command");
   continue;
  }
  if(pose(s,5,gx,gy,gd))return 1;
  SG_REQUIRE(dm1sg_wait_route(s,fb,gx,gy,gd),
   "fresh live-group route returns to the actual button approach after its prior source command settles");
 }
 return 0;
}

static int dm1_pc34_map5_south_grave_route_real(M11_GameViewState *s,unsigned char *fb)
{
 SG_REQUIRE(pose(s,5,21,16,0)&&dm1wt_poison(s),"resume the real northern grave checkpoint");dm1m4_frontier(s);dm1m4_stats(s,"preSouthernReturn");
 unsigned short retained[3*CHAMPION_SLOT_COUNT];int count=0;
 for(int h=0;h<3;h++)for(int k=0;k<CHAMPION_SLOT_COUNT;k++){unsigned short t=s->world.party.champions[h].inventory[k];if(t!=THING_NONE){SG_REQUIRE(dm1cavern_owners(s,t)==1,"all prior carried lifetimes start unique");retained[count++]=t;if(THING_GET_TYPE(t)==THING_TYPE_JUNK){int amount=dm1_inventory_food_amount_from_icon_pc34(M11_GameView_GetObjectIconIndexForThing(s,t));if(amount>0)fprintf(stderr,"South actual carried food Thing%04x recipientOwner%d slot%d nutrition%d\n",t,h,k,amount);}}}
 SG_REQUIRE(dm1sg_return(s,fb),"actual living-group-aware return and genuine closed north barrier precede southern entry");dm1m4_frontier(s);
 SG_REQUIRE(dm1sg_recover(s,fb),"actual finite paid Vi recovery preserves native inventory and hero owners");
 SG_REQUIRE(dm1sg_iaido_front(s,fb),"actual F0070 formation places the highest-HP fighter in front before the southern Eye route");
 if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES"))
  SG_REQUIRE(dm1sg_brew_vi(s,fb),"actual paid Vi is prepared in the original flask before Door72 opens");
 dm1m4_stats(s,"preSouthernDoor");
 SG_REQUIRE(dm1sg_wait_route(s,fb,15,22,1),"ordinary group-aware movement/combat reaches the actual west-side approach to Door72 at16,22");
 SG_REQUIRE(dm1sg_rest_for_eye(s),"safe ordinary mana recovery precedes the material Wizard Eye route");
 unsigned char *door=&s->world.dungeon->tiles[5].squareData[16*s->world.dungeon->maps[5].height+22];
 SG_REQUIRE(dm1sg_settle_at(s,fb,15,22,1),"source queue is empty at the actual west-side Door72 button position");
 if(s->inventoryPanelActive)SG_REQUIRE(dm1heal_close_inventory(s,fb,0),"the ordinary inventory panel closes before clicking a D1C door button");
 SG_REQUIRE(!s->inventoryPanelActive&&!s->resting,"the game view owns the mouse before the native south door-button command");
 uint32_t buttonTick=s->world.gameTick;unsigned short cursorBefore=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s),frontThing=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,5,16,22);int frontX=-1,frontY=-1,frontElement=-1;
 SG_REQUIRE(M11_GameView_ProbeViewportRenderMetadata(s,1,0,&frontX,&frontY,&frontElement,NULL,NULL,NULL,NULL)&&frontX==16&&frontY==22&&frontElement==DUNGEON_ELEMENT_DOOR&&frontThing==0x0048,"the visible D1C front sample is exactly Door72 at (16,22) and Door72 is first in its compact C04 chain");
 SG_REQUIRE(chain_has(s,5,16,22,0x0048)&&s->world.things->doors[72].button&&dm1topaz_word(s->world.things->rawThingData[0]+72*4+2)==0x0061&&(*door&7)==4&&cursorBefore==THING_NONE&&dm1heal_click(s,fb,167,81),"empty leader hand and actual D1C Door72 button hitbox receive ordinary input");
 int doorPending=0;for(int e=0;e<dm1wt_event_rows(s);e++){struct TimelineEvent_Compat event;if(dm1wt_event_at(s,e,&event))doorPending+=event.kind==TIMELINE_EVENT_DOOR_ANIMATE&&event.mapIndex==5&&event.mapX==16&&event.mapY==22;}
 if(!((*door&7)==0||doorPending>0)){int allDoorEvents=0,parent=DM1_V1_MouseRoutes_CommandForScreenPointPc34Compat(DM1_V1_MOUSE_LIST_INTERFACE_PC34,167,81,DM1_V1_MOUSE_MASK_LEFT_PC34,NULL,NULL);for(int e=0;e<dm1wt_event_rows(s);e++){struct TimelineEvent_Compat event;if(!dm1wt_event_at(s,e,&event)||event.kind!=TIMELINE_EVENT_DOOR_ANIMATE)continue;allDoorEvents++;fprintf(stderr,"South Door72 other C01 map%d:%d,%d due%u\n",event.mapIndex,event.mapX,event.mapY,event.fireAtTick);}fprintf(stderr,"South Door72 click diagnostic cursor%04x pose%d,%d,d%d tile%02x tick%u->%u parent%d boundary%d fault%d dispatch%d projectilePhase%d queue%d locked%d head%d/%d/%d eyeDelay%d food%d inventory%d rest%d allDoorEvents%d\n",cursorBefore,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,*door,buttonTick,s->world.gameTick,parent,F0884_ORCH_SourceInputBoundaryReady_Compat(&s->world),s->world.pc34NativeTimelineFault,s->world.pc34NativeDispatchActive,s->world.pc34CurrentProjectileEvent.phase,s->dm1V1MovementPipeline.commandQueue.count,s->dm1V1MovementPipeline.commandQueue.locked,s->dm1V1MovementPipeline.commandQueue.count?s->dm1V1MovementPipeline.commandQueue.commands[0].command:-1,s->dm1V1MovementPipeline.commandQueue.count>1?s->dm1V1MovementPipeline.commandQueue.commands[1].command:-1,s->dm1V1MovementPipeline.commandQueue.count>2?s->dm1V1MovementPipeline.commandQueue.commands[2].command:-1,M11_GameView_Dm1SourceEyeDelayPending(s),s->v1FoodCommandPending,s->inventoryPanelActive,s->resting,allDoorEvents);}
 SG_REQUIRE(s->world.gameTick==buttonTick+1&&((*door&7)==0||doorPending>0),"the actual rendered Door72 button produces its native door state or a scheduled C01 event");
 for(int q=0;q<64&&(*door&7);q++){
  int idle=M11_GameView_AdvanceIdleTick(s);
  if(idle==M11_GAME_INPUT_IGNORED||!dm1wt_poison(s)){
   int pending=0;for(int e=0;e<dm1wt_event_rows(s);e++){struct TimelineEvent_Compat event;if(dm1wt_event_at(s,e,&event))pending+=event.kind==TIMELINE_EVENT_DOOR_ANIMATE&&event.mapIndex==5&&event.mapX==16&&event.mapY==22;}
   fprintf(stderr,"South Door72 abort input%d state%u pending%d tick%u hp%u/%u/%u poison%d\n",idle,*door&7,pending,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,dm1wt_poison(s));
   SG_REQUIRE(0,"native Eye/projectile/door consequences stay live while the actual barrier opens");
  }
 }
 SG_REQUIRE((*door&7)==0,"the actual native Door72 animation really opens the south room");dm1m4_frontier(s);
 const int buttons[2][4]={{170,19,20,3},{169,20,23,0}};int order[2]={0,1},mask=3;
 if(!dm1rr_one(s,19,20,3,0)&&dm1rr_one(s,20,23,0,0)){order[0]=1;order[1]=0;}
 fprintf(stderr,"South actual accessible-button order%d,%d ANDinitial3 GT%u\n",buttons[order[0]][0],buttons[order[1]][0],s->world.gameTick);
 for(int n=0;n<2;n++){
  const int *b=buttons[order[n]];int bit=b[0]==170?0:1;SG_REQUIRE(dm1sg_button_approach(s,fb,b[1],b[2],b[3])&&s->world.things->sensors[b[0]].sensorType==1&&s->world.things->sensors[b[0]].targetMapX==21&&s->world.things->sensors[b[0]].targetMapY==24&&s->world.things->sensors[b[0]].targetCell==bit,"actual source button selects only the two required AND bits");
  int wx=b[0]==170?18:20,wy=b[0]==170?20:22,wallCell=(s->world.party.direction+2)&3;
  int actualCellOwner=0;unsigned short wallThing=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,5,wx,wy);
  for(int guard=0;guard<32&&wallThing!=THING_NONE&&wallThing!=THING_ENDOFLIST;guard++,wallThing=F0512_DUNGEON_GetThingNext_Compat(s->world.things,wallThing))actualCellOwner|=wallThing==(unsigned short)((wallCell<<14)|(THING_TYPE_SENSOR<<10)|b[0]);
  SG_REQUIRE(actualCellOwner&&wallCell==(b[0]==170?1:2)&&dm1g3_sensor(s,b[0],0xfffe,0x0001,0xd0d0,b[0]==170?0xc540:0xc550),"the actual required wall Thing cell faces this precise source stand square; target cell is a separate field");
  M11_GameView_Draw(s,fb,320,200);uint32_t t=s->world.gameTick;
  int mx=0,my=0,elem=0,ord=0,global=-1,set=-1;
  DM1_WallOrnamentHostMaterialReceiptPc34 material;DM1_WallOrnamentZoneBlitPc34 zone;
  SG_REQUIRE(M11_GameView_ProbeViewportRenderMetadata(s,1,0,&mx,&my,&elem,&ord,NULL,NULL,NULL)&&mx==wx&&my==wy&&elem==DUNGEON_ELEMENT_WALL&&ord>0&&ord<=16&&s->ornamentCacheLoaded[5]&&s->dm1PcWallOrnamentLayoutStatus>0,"button wall has its actual rendered front ornament");
  global=s->wallOrnamentIndices[5][ord-1];set=dm1_v1_wall_ornament_coord_set_index_pc34(global);
  SG_REQUIRE(set>=0&&set<=8&&dm1_v1_wall_ornament_native_material_pc34(global,12,&material),"original button ornament resolves to its source material");
  const M11_AssetSlot *slot=M11_AssetLoader_Load(&s->assetLoader,(unsigned)material.plan.graphicIndex);
  SG_REQUIRE(slot&&slot->loaded&&dm1_v1_wall_ornament_layout_zone_pc34(s->dm1PcWallOrnamentLayout[set*15+14],slot->width,slot->height,&zone),"button material resolves to its actual F0791 click rectangle");
  fprintf(stderr,"South button%d native front%d,%d ord%d global%d set%d zone%d,%d,%d,%d T%u\n",b[0],mx,my,ord,global,set,zone.dstX,zone.dstY,zone.width,zone.height,t);
  SG_REQUIRE(dm1heal_click(s,fb,zone.dstX+zone.width/2,33+zone.dstY+zone.height/2)&&s->world.gameTick==t+1,"actual rendered F0791 button click queues the source switch action");
  int queued=0;for(int q=0;q<dm1wt_event_rows(s);q++){struct TimelineEvent_Compat e;if(dm1wt_event_at(s,q,&e))queued+=e.kind==TIMELINE_EVENT_SQUARE_STATE&&e.mapIndex==5&&e.mapX==21&&e.mapY==24&&e.aux0==6&&e.aux1==2&&e.cell==bit&&e.fireAtTick==t+1;}
  mask^=1<<bit;
  SG_REQUIRE(queued==1&&M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s)&&s->world.things->sensors[166].sensorData==mask&&dm1topaz_word(s->world.things->rawThingData[3]+166*8+2)==((mask<<7)|5),"actual required C06TOGGLE changes precisely its own AND166 bit in both raw and typed state");
  if(n==0){
   int eyeX=-1,eyeY=-1;unsigned eyeCells=0;
   if(locate_group(s,43,&eyeX,&eyeY,&eyeCells)==5&&eyeY==23&&(eyeX==19||eyeX==20)){
    SG_REQUIRE(s->world.party.champions[0].hp.current>=24&&s->world.party.champions[1].hp.current>=40&&s->world.party.champions[2].hp.current>=24&&dm1sg_wait_route(s,fb,17,21,3)&&s->world.party.champions[0].hp.current>=24&&s->world.party.champions[1].hp.current>=40&&s->world.party.champions[2].hp.current>=24,"ordinary westward retreat draws the live Eye away from the southern button stand before a fresh route plan");
    fprintf(stderr,"South Eye source lure from first button Eye%d,%d->",eyeX,eyeY);
    locate_group(s,43,&eyeX,&eyeY,&eyeCells);fprintf(stderr,"%d,%d party%d,%d GT%u\n",eyeX,eyeY,s->world.party.mapX,s->world.party.mapY,s->world.gameTick);
   }
  }
  if(n){int out=0;for(int q=0;q<dm1wt_event_rows(s);q++){struct TimelineEvent_Compat e;if(dm1wt_event_at(s,q,&e))out+=e.kind==TIMELINE_EVENT_SQUARE_STATE&&e.mapIndex==5&&e.mapX==20&&e.mapY==21&&e.aux0==7&&e.aux1==0&&e.cell==0&&e.fireAtTick==t+2;}SG_REQUIRE(out==1,"the actual matching AND owns its own outgoing C07SET at dispatchT+Value");}
 }
 SG_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s)&&(s->world.dungeon->tiles[5].squareData[20*s->world.dungeon->maps[5].height+21]&4)&&dm1sg_wait_route(s,fb,21,21,0),"real matching AND output opens the key passage before fresh-C04 replanning reaches the actual key alcove");
 SG_REQUIRE(chain_has(s,5,21,21,0x282e)&&dm1cavern_owners(s,0x282e)==1&&s->world.things->junks[46].type==9&&dm1topaz_word(s->world.things->rawThingData[10]+46*4+2)==0x0089,"the third original Iron key has one authentic floor owner before actual pickup");
 int key=0;for(int pick=0;pick<2&&!key;pick++){
  SG_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM)!=M11_GAME_INPUT_IGNORED,"actual floor pickup selects the genuine key/armour stack");unsigned short t=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
  SG_REQUIRE(dm1cavern_owners(s,t)==1,"every actually selected item has one cursor owner");
  if((t&0x3fff)==0x282e){SG_REQUIRE(s->world.things->junks[46].type==9&&dm1topaz_word(s->world.things->rawThingData[10]+46*4+2)==0x0089&&M11_GameView_GetObjectIconIndexForThing(s,t)==176,"actual third Iron282E has the original raw payload and icon176");key=1;}else SG_REQUIRE((t&0x3fff)==0x1854,"only the original armour1854 shares this real key pile");
  SG_REQUIRE(dm1gem_store(s,fb),"ordinary inventory UI stows the exact selected native item");
 }
 SG_REQUIRE(key&&dm1cavern_owners(s,0x282e)==1&&dm1cavern_owners(s,0x282f)==1&&dm1cavern_owners(s,0x2911)==1,"all three distinct genuine Iron lifetimes are carried without aliasing or duplication");
 for(int k=0;k<count;k++)SG_REQUIRE(dm1cavern_owners(s,retained[k])==1,"all actually carried lifetimes remain unique; the earlier source-consumed coin was already absent at entry");
 dm1m4_stats(s,"actualSouthernGrave");dm1m4_frontier(s);fprintf(stderr,"South grave PASS actual AND166 and third Iron282E GT%u\n",s->world.gameTick);return 1;
}

#undef SG_REQUIRE

#endif
