/* Actual return after the northern grave. Skeleton44 may still be alive when
 * the north route is complete, so preserve its current native C04 owner and
 * let ordinary C04-aware navigation route around it. */
#ifndef DM1_PC34_MAP5_SOUTH_GRAVE_RETURN_REAL_H
#define DM1_PC34_MAP5_SOUTH_GRAVE_RETURN_REAL_H
/* Current source owners, not initial positions, govern a living retry. */
static int dm1sg_attack_adjacent_group(M11_GameViewState *s,unsigned char *fb,int gi);
static int dm1sg_return_skeleton_owner(M11_GameViewState *s)
{
 const struct DungeonGroup_Compat *g=&s->world.things->groups[44];
 const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_GROUP]+44*16;
 int count=(dm1topaz_word(raw+14)>>5)&3;
 int activeSlot=-1,activeCount=0;
 for(int i=0;i<s->world.creatureAICount;i++)if(s->world.creatureAI[i].reserved0==44&&
  s->world.creatureAI[i].groupMapIndex==5&&s->world.pc34ActiveGroupSourceSlotValid[i]==1){
  activeSlot=s->world.pc34ActiveGroupSourceSlot[i];activeCount++;
 }
 /* GROUP.C F0183 publishes the current-map ACTIVE_GROUP slot in raw C04
  * byte 5; F0189 invalidates that slot on death but leaves byte 5 stale.
  * Only the PC 3.4 event list keeps that slot there; the other editions'
  * list leaves the packed cells. */
 int ownerByte=F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline)?activeSlot:g->cells;
 if(raw[5]!=ownerByte||activeCount!=1||g->count!=count||g->creatureType!=12)
  fprintf(stderr,"South Skeleton44 type%d/%d count%d/%d next%04x/%04x slot%04x/%04x HP%u active%d byte5=%d slot%d\n",
   g->creatureType,raw[4],g->count,count,g->next,dm1topaz_word(raw),g->slot,dm1topaz_word(raw+2),
   g->health[0],activeCount,raw[5],activeSlot);
 SG_REQUIRE(g->creatureType==12&&raw[4]==12&&g->count==count&&
  dm1topaz_word(raw)==g->next&&dm1topaz_word(raw+2)==g->slot&&
  (g->health[0]?(activeCount==1&&raw[5]==ownerByte):(activeCount==0&&g->next==THING_NONE)),
  "original Skeleton44 retains congruent native identity, count, cells, links and possessions");
 for(int k=0;k<4;k++)SG_REQUIRE(g->health[k]==dm1topaz_word(raw+6+k*2)&&
  (!g->health[0]||k>count||g->health[k]>0),
  "all source Skeleton44 HP words agree and every current active member is genuinely alive");
 int x=-1,y=-1;unsigned cells=0;
 SG_REQUIRE(dm1cavern_owners(s,0x102c)==(g->health[0]?1:0)&&
  (!g->health[0]||locate_group(s,44,&x,&y,&cells)==5),
  "the actually living Skeleton44 has one current map5 floor owner; no retired owner is invented");
 return 1;
}
static void dm1sg_return_retry_diagnostic(M11_GameViewState *s,int phase,int path)
{
 const struct DungeonGroup_Compat *g=&s->world.things->groups[44];
 int x=-1,y=-1;unsigned cells=0;int map=locate_group(s,44,&x,&y,&cells),active=0,pending=0;
 unsigned door=s->world.dungeon->tiles[5].squareData[16*s->world.dungeon->maps[5].height+17]&7;
 for(int i=0;i<s->world.creatureAICount;i++)active+=s->world.creatureAI[i].groupMapIndex==5&&s->world.creatureAI[i].reserved0==44;
 for(int q=0;q<dm1wt_event_rows(s);q++) {
  struct TimelineEvent_Compat event;if(!dm1wt_event_at(s,q,&event))continue;
  const struct TimelineEvent_Compat *e=&event;
  if(e->mapIndex==5&&((e->mapX==16&&e->mapY==17)||
     (e->kind==TIMELINE_EVENT_CREATURE_REACTION&&e->aux0==44))) {
   ++pending;
   fprintf(stderr,"South return actual pending phase%d kind%d due%u map%d:%d,%d cell%d aux%d/%d/%d/%d/%d T%u\n",
    phase,e->kind,e->fireAtTick,e->mapIndex,e->mapX,e->mapY,e->cell,e->aux0,e->aux1,e->aux2,e->aux3,e->aux4,s->world.gameTick);
  }
 }
 fprintf(stderr,"South return actual retry phase%d path%d party%d:%d,%d,d%d Skeleton44 map%d:%d,%d count%d HP%u/%u/%u/%u cells%02x owners%d AIowners%d Door73state%u pending%d T%u\n",
  phase,path,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,
  map,x,y,g->count+1,g->health[0],g->health[1],g->health[2],g->health[3],cells,
  dm1cavern_owners(s,0x102c),active,door,pending,s->world.gameTick);
}
static int dm1sg_return_button_approach(M11_GameViewState *s,unsigned char *fb)
{
 for(int phase=0;phase<256;phase++) {
  SG_REQUIRE(dm1cavern_wait_step_gate(s)&&dm1wt_poison(s)&&dm1sg_return_skeleton_owner(s),
   "every bounded return decision ages real gates and revalidates the actual living party and Skeleton44 owner");
  if(pose(s,5,17,17,3))return 1;
  int path=dm1rr_one(s,17,17,3,0);
  dm1sg_return_retry_diagnostic(s,phase,path);
  if(path)SG_REQUIRE(dm1rr_one(s,17,17,3,1)&&dm1wt_poison(s)&&dm1sg_return_skeleton_owner(s),
   "one actual free source edge approaches the reverse button before fresh replanning");
  else {
   static const int moves[4]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT};
   static const M12_MenuInput inputs[4]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT};
   int best=-1,bestDistance=INT_MAX;struct MovementResult_Compat edge,selected;
   for(int k=0;k<4;k++)if(F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&s->world.party,moves[k],&edge)&&edge.newMapIndex==5){
    unsigned char tile=s->world.dungeon->tiles[5].squareData[edge.newMapX*s->world.dungeon->maps[5].height+edge.newMapY];int element=tile>>5;
    if(dm1m4_group(s,5,edge.newMapX,edge.newMapY)>=0||element==DUNGEON_ELEMENT_STAIRS||(element==DUNGEON_ELEMENT_PIT&&(tile&8)&&!(tile&1))||(element==DUNGEON_ELEMENT_TELEPORTER&&(tile&8)))continue;
    int dx=edge.newMapX-17,dy=edge.newMapY-17;if(dx<0)dx=-dx;if(dy<0)dy=-dy;
    if(dx+dy<bestDistance){best=k;bestDistance=dx+dy;selected=edge;}
   }
   int here=s->world.party.mapX-17;if(here<0)here=-here;int dy=s->world.party.mapY-17;if(dy<0)dy=-dy;int currentDistance=here+dy;
   if(best>=0&&bestDistance<currentDistance)SG_REQUIRE(M11_GameView_HandleInput(s,inputs[best])!=M11_GAME_INPUT_IGNORED&&pose(s,5,selected.newMapX,selected.newMapY,selected.newDirection)&&dm1wt_poison(s)&&dm1sg_return_skeleton_owner(s),
    "one ordinary sidestep reduces distance to the reverse button before fresh C04 replanning");
   else {
    int sx=-1,sy=-1;unsigned cells=0;int smap=locate_group(s,44,&sx,&sy,&cells);
    if(smap==5&&s->world.things->groups[44].health[0]&&abs(sx-s->world.party.mapX)+abs(sy-s->world.party.mapY)==1)
     SG_REQUIRE(dm1sg_attack_adjacent_group(s,fb,44)&&dm1wt_poison(s)&&dm1sg_return_skeleton_owner(s),
      "ordinary combat handles the genuinely adjacent live Skeleton blocking every improving return step");
    else SG_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s)&&dm1sg_return_skeleton_owner(s),
     "one AI-active tick lets the living blocker move when no safe improving sidestep is currently available");
   }
  }
 }
 if(pose(s,5,17,17,3))return dm1sg_return_skeleton_owner(s);
 dm1sg_return_retry_diagnostic(s,256,dm1rr_one(s,17,17,3,0));
 return 0;
}
static int dm1sg_return(M11_GameViewState *s,unsigned char *fb)
{
 const struct DungeonGroup_Compat *g=&s->world.things->groups[44];
 const unsigned char *raw=s->world.things->rawThingData[4]+44*16;
 /* GROUP.C may leave stale values in inactive health slots. Preserve the
  * native count/health agreement and the genuine current owner either way. */
 int rawCount=(dm1topaz_word(raw+14)>>5)&3;
 SG_REQUIRE(g->count==rawCount,"retired native raw/typed Count remains congruent");
 for(int i=0;i<4;i++){
  SG_REQUIRE(g->health[i]==dm1topaz_word(raw+6+i*2),"all native health slots remain raw/typed congruent, including inactive stale values");
  if(i<=rawCount&&g->health[0])SG_REQUIRE(g->health[i]>0,"every active Skeleton44 member remains alive under the actual native group owner");
 }
 SG_REQUIRE(dm1cavern_owners(s,0x102c)==(g->health[0]?1:0),"the living Skeleton44, if any, remains one genuine current C04 owner");
 fprintf(stderr,"South actual Skeleton44 Count%d rawTypedHealth%u/%u/%u/%u owner%d\n",rawCount,g->health[0],g->health[1],g->health[2],g->health[3],dm1cavern_owners(s,0x102c));
 unsigned char *door=&s->world.dungeon->tiles[5].squareData[16*s->world.dungeon->maps[5].height+17];
 SG_REQUIRE(dm1sg_return_button_approach(s,fb),"bounded actual living-blocker retry reaches the real reverse-side Door73 button");
 if((*door&7)==4)SG_REQUIRE(dm1heal_click(s,fb,167,81),"the genuinely closed Door73 can be reopened only through its actual reverse-side button");
 for(int q=0;q<64&&(*door&7);q++)SG_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"native door phases really open the reverse-side barrier before passage");
 SG_REQUIRE((*door&7)==0&&dm1rr_walk(s,15,17,1),"real native open-door passage returns to the actual outside button");
 if((*door&7)==0)SG_REQUIRE(dm1heal_click(s,fb,167,81),"the actual north button closes the real barrier behind the returned party");
 for(int q=0;q<64&&(*door&7)!=4;q++)SG_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"only native phases complete the true shelter door");
 SG_REQUIRE((*door&7)==4,"actual north barrier is fully closed before any slow recovery UI");return 1;
}

#endif
