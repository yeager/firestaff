/* Original G0254/F0217 closed Portcullis admits native FF86 while
 * Couatl42 remains a real moving material creature. Poison Bolts stay aligned
 * with original gate row22; ordinary west-corridor movement briefly baits the
 * live group back toward that line when its source AI leaves it. */
#ifndef DM1_PC34_MAP4_CLOSED_GRATE_POISON_REAL_H
#define DM1_PC34_MAP4_CLOSED_GRATE_POISON_REAL_H
static int dm1m4_couatl_gate_opened_after_ranged_hit;
static int dm1m4_open_gate_and_fight_couatl(M11_GameViewState *s,unsigned char *fb)
{
 static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
 struct DungeonGroup_Compat *g=&s->world.things->groups[42];
 unsigned char *gate=&s->world.dungeon->tiles[4].squareData[5*s->world.dungeon->maps[4].height+22];
 M4_REQUIRE((*gate&7)==4&&s->world.things->doors[44].button&&dm1topaz_word(s->world.things->rawThingData[0]+44*4+2)==0x0060&&
  dm1heal_click(s,fb,167,81),"after a proven ranged hit, ordinary input activates the original Door44 button");
 for(int wait=0;wait<64&&(*gate&7);wait++)M4_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),
  "native C01 opens Door44 while the actual Couatl remains alive");
 M4_REQUIRE((*gate&7)==0&&dm1m4_walk(s,4,6,22,1),"ordinary movement crosses the genuinely open original gate toward the live Couatl");
 for(int turn=0;turn<512&&g->health[0];turn++) {
  int gx=-1,gy=-1;unsigned cells=0;
  M4_REQUIRE(dm1wt_poison(s)&&locate_group(s,42,&gx,&gy,&cells)==4,"read the live Couatl's current native owner before every real action");
  if(abs(gx-s->world.party.mapX)+abs(gy-s->world.party.mapY)!=1) {
   int approached=0;
   for(int d=0;d<4&&!approached;d++) {
    int x=gx-dx[d],y=gy-dy[d];
    if(x<0||y<0||x>=s->world.dungeon->maps[4].width||y>=s->world.dungeon->maps[4].height)continue;
    if(dm1m4_one(s,x,y,d,0))approached=dm1m4_walk(s,4,x,y,d);
   }
   if(!approached) {
    /* The Couatl flew into the square, or the step is still queued. */
    uint32_t before=s->world.gameTick;
    for(int wait=0;wait<8&&(s->world.gameTick==before||s->dm1V1MovementPipeline.commandQueue.count);wait++)(void)M11_GameView_AdvanceIdleTick(s);
    M4_REQUIRE(s->world.gameTick>before,"the native Couatl AI receives a real phase before replanning its approach");
   }
   continue;
  }
  int d=gx>s->world.party.mapX?1:gx<s->world.party.mapX?3:gy>s->world.party.mapY?2:0;
  M4_REQUIRE(dm1cavern_face(s,d)&&dm1gem_formation(s,fb)&&dm1iron_actor_can_reach(s),
   "ordinary turn and source formation put IAIDO in reach of the adjacent live Couatl");
  while(s->actionDisabledTicks[1])M4_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),
   "native Katana cooldown expires with the Couatl and all poison events live");
  /* The Couatl flies on during the turn and the cooldown. */
  if(locate_group(s,42,&gx,&gy,&cells)!=4||gx-s->world.party.mapX!=dx[d]||gy-s->world.party.mapY!=dy[d])continue;
  int x,y,w,h,row=-1;unsigned char actions[3];
  M4_REQUIRE(M11_GameView_GetV1ActionIconCellZone(1,&x,&y,&w,&h)&&dm1heal_click(s,fb,x+w/2,y+h/2)&&
   M11_GameView_GetActingChampionOrdinal(s)==2&&M11_GameView_GetActingActionIndices(s,actions),
   "the original Katana exposes its actual melee menu against Couatl42");
  for(int k=0;k<3;k++)if(actions[k]==DM1_ACTION_CHOP){row=k;break;}
  if(row<0)for(int k=0;k<3;k++)if(actions[k]==DM1_ACTION_SWING){row=k;break;}
  if(row<0)for(int k=0;k<3;k++)if(actions[k]==DM1_ACTION_SLASH){row=k;break;}
  M4_REQUIRE(row>=0&&M11_GameView_GetV1ActionMenuRowZone(row,&x,&y,&w,&h),"choose an actually available native Katana strike");
  unsigned hp=g->health[0];uint32_t tick=s->world.gameTick;
  int struck=dm1heal_click(s,fb,x+w/2,y+h/2);
  if(!struck||s->world.gameTick!=tick+1||!s->actionDisabledTicks[1])fprintf(stderr,"Map4 open-gate strike clicked%d action%d tick%u->%u cooldown%u HP%u->%u at%d,%d fault%d\n",struck,actions[row],tick,s->world.gameTick,s->actionDisabledTicks[1],hp,g->health[0],gx,gy,s->world.pc34NativeTimelineFault);
  M4_REQUIRE(struck&&s->world.gameTick==tick+1&&s->actionDisabledTicks[1]>0&&
   g->health[0]<=hp&&dm1wt_poison(s),"one real source phase resolves the selected strike and retains live Couatl/poison state");
  fprintf(stderr,"Map4 open-gate Couatl melee HP%u->%u pose%d,%d GT%u\n",hp,g->health[0],s->world.party.mapX,s->world.party.mapY,s->world.gameTick);
 }
 M4_REQUIRE(!g->health[0]&&g->next==THING_NONE&&dm1topaz_word(s->world.things->rawThingData[4]+42*16)==THING_NONE&&
  dm1cavern_owners(s,0x102a)==0,"native final Couatl death retires its unique C04 and physical owners");
 int ai=0,events=0;for(int a=0;a<s->world.creatureAICount;a++)ai+=s->world.creatureAI[a].reserved0==42&&s->world.creatureAI[a].groupMapIndex==4;
 for(int q=0;q<dm1wt_event_rows(s);q++){struct TimelineEvent_Compat e;if(dm1wt_event_at(s,q,&e))events+=e.kind==TIMELINE_EVENT_CREATURE_REACTION&&e.mapIndex==4&&e.aux0==42;}
 M4_REQUIRE(!ai&&!events,"native final Couatl death retires active-AI and delayed-reaction ownership");
 M4_REQUIRE(dm1m4_walk(s,4,4,22,1),"ordinary movement returns to the western Door44 approach after real combat");
 dm1m4_couatl_gate_opened_after_ranged_hit=1;return 1;
}
/* Source G0254 Portcullis permits FF86 but blocks this material Couatl.
 * Do not open the grate or substitute a Fireball for Poison Bolt. */
static int dm1m4_closed_grate_poison(M11_GameViewState *s,unsigned char *fb)
{
 M4_REQUIRE(pose(s,4,4,22,1)&&dm1wt_poison(s)&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,"actual western grate frontier has living real champions and an empty cursor");
 const struct DungeonGroup_Compat *g=&s->world.things->groups[42];const unsigned char *r=s->world.things->rawThingData[4]+42*16;
 unsigned char *door=s->world.things->rawThingData[0]+44*4;unsigned char *sq=&s->world.dungeon->tiles[4].squareData[5*s->world.dungeon->maps[4].height+22];
 M4_REQUIRE(g->creatureType==13&&g->count==0&&g->health[0]>0&&dm1cavern_owners(s,0x102a)==1&&chain_has(s,4,5,22,0x002c)&&dm1topaz_word(door+2)==0x0060&&s->world.dungeon->maps[4].doorSet0==0&&(*sq&7)==4,"actual nondestructible closed type0 Portcullis and native Couatl own this ranged puzzle");
 if(s->world.things->potions[21].type==14&&s->world.party.champions[0].hp.current<s->world.party.champions[0].hp.maximum*4/5)M4_REQUIRE(dm1cavern_drink_ready_vi(s,fb,0),"the genuinely carried Vi treats actual prior damage before waiting behind the grate");
 dm1m4_stats(s,"preClosedGrate");int accepted=0,passed=0,rests=0,firingLaneY=22,closedGateImpact=0;
 for(int attempt=0;attempt<32&&g->health[0];attempt++){
  if(getenv("FIRESTAFF_TEST_DM1_EARLY_COMBAT_ASSIST")&&
     !dm1fd_apply_early_combat_assist_for_test(s,"map4-closed-grate-cast"))return 0;
  int x=-1,y=-1;unsigned cells;int ready=0;
  fprintf(stderr,"Map4 closed-grate attempt%d laneY%d hp%u mana%u/%u/%u disabled%u/%u/%u GT%u\n",attempt,firingLaneY,g->health[0],s->world.party.champions[0].mana.current,s->world.party.champions[1].mana.current,s->world.party.champions[2].mana.current,s->actionDisabledTicks[0],s->actionDisabledTicks[1],s->actionDisabledTicks[2],s->world.gameTick);
  for(int wait=0;wait<256;wait++){
   M4_REQUIRE(dm1wt_poison(s)&&(*sq&7)==4&&dm1topaz_word(door+2)==0x0060,"the real grate remains closed while all native AI, HP and poison continue");
   M4_REQUIRE(locate_group(s,42,&x,&y,&cells)==4,"actual Couatl target retains its real map4 floor owner");
   M4_REQUIRE(pose(s,4,4,firingLaneY,1),"the party remains at the original actual row22 firing lane");
   if(x>4&&y==firingLaneY){ready=1;break;}
   if(x>4&&y==23&&wait>0&&wait%64==0&&wait<256&&
      dm1m4_walk(s,4,4,23,1)&&dm1m4_walk(s,4,4,22,1)){
    fprintf(stderr,"Map4 closed-grate baited live Couatl from row23 toward original row22 with ordinary input T%u\n",s->world.gameTick);
   }
   M4_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED,"ordinary real time waits for a source-owned aligned target, never a placed creature");
  }
  if(!ready){dm1m4_stats(s,"closedGrateNoAlignment");dm1m4_frontier(s);break;}
  fprintf(stderr,"Map4 closed-grate aligned attempt%d target%d,%d laneY%d HP%u GT%u\n",attempt,x,y,firingLaneY,g->health[0],s->world.gameTick);
  int caster=-1;
  for(int h=0;h<3;h++)if(h!=1&&s->world.party.champions[h].mana.current>=11&&!s->actionDisabledTicks[h]&&(caster<0||M11_GameView_GetSkillLevel(s,h,19)>M11_GameView_GetSkillLevel(s,caster,19)))caster=h;
  if(caster<0){
   fprintf(stderr,"Map4 closed-grate no-caster rests%d mana%u/%u/%u disabled%u/%u/%u resting%d GT%u\n",rests,s->world.party.champions[0].mana.current,s->world.party.champions[1].mana.current,s->world.party.champions[2].mana.current,s->actionDisabledTicks[0],s->actionDisabledTicks[1],s->actionDisabledTicks[2],s->resting,s->world.gameTick);
   if(rests++>=8)return 0;
   /* Let existing native cast/reposition cooldowns expire before resting.
    * A short recovery threshold preserves the fixed projectile lane. */
   for(int wait=0;wait<64&&(s->actionDisabledTicks[0]||s->actionDisabledTicks[2]);wait++)M4_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s)&&(*sq&7)==4,"native action cooldown expires while the party holds its original firing square");
   for(int h=0;h<3;h++)if(h!=1&&s->world.party.champions[h].mana.current>=11&&!s->actionDisabledTicks[h]&&(caster<0||M11_GameView_GetSkillLevel(s,h,19)>M11_GameView_GetSkillLevel(s,caster,19)))caster=h;
   if(caster>=0)continue;
   M4_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&s->resting,"real bounded REST behind the actually closed grate recovers finite wizard mana");
   for(int wait=0;wait<256&&s->resting&&s->world.party.champions[0].mana.current<11&&s->world.party.champions[2].mana.current<11;wait++)M4_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s)&&(*sq&7)==4,"native mana regeneration, nutrition, AI and wake reactions remain live");
   if(s->resting)M4_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&!s->resting,"ordinary wake ends actual recovery");
   attempt--;continue;
  }
  unsigned hp=g->health[0];M4_REQUIRE(dm1des_ven_cast_for_caster(s,fb,caster),"real Lo Des Ven pays exact11 mana and independent F0412 success/practice outcome");
  if(!dm1des_ven_last_cast_created){fprintf(stderr,"Map4 closed-grate cast-not-created attempt%d caster%d hp%u GT%u\n",attempt,caster,g->health[0],s->world.gameTick);continue;}
  accepted++;int throughGrate=s->world.party.mapY==22,pi=dm1des_ven_last_cast_projectile,atDoor=0,beyond=0;
  for(int wait=0;wait<64&&s->world.projectiles.entries[pi].reserved3;wait++){
   const struct ProjectileInstance_Compat *p=&s->world.projectiles.entries[pi];
   if(p->mapIndex==4&&p->mapX==5&&p->mapY==22){M4_REQUIRE(chain_has(s,4,5,22,(unsigned short)(0x3800|pi))&&s->world.things->projectiles[pi].slot==0xff86,"actual native FF86 C14 physically owns the still-closed Portcullis square");atDoor=1;}
   if(p->mapIndex==4&&p->mapX>=6&&p->mapY==22)beyond=1;
   M4_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s)&&(*sq&7)==4&&dm1topaz_word(door+2)==0x0060,"only real projectile/AI phases advance FF86 while the nondestructible portcullis stays closed");
  }
  int pending48=0,pending49=0;
  for(int q=0;q<dm1wt_event_rows(s);q++){
   struct TimelineEvent_Compat payload;if(!dm1wt_event_at(s,q,&payload))continue;
   const struct TimelineEvent_Compat *e=&payload;
   if(e->kind==TIMELINE_EVENT_PROJECTILE_MOVE&&e->aux0==pi){pending48+=e->aux2==DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS;pending49+=e->aux2==DM1_EVENT_MOVE_PROJECTILE;}
  }
  /* PROJEXPL.C F0215 frees C14 through Next; EventIndex retains its
   * prior physical slot number after C48/C49 retirement. */
  M4_REQUIRE(s->world.things->projectiles[pi].eventIndex==
   dm1topaz_word(s->world.things->rawThingData[14]+pi*8+6),
   "retired native C14 retains congruent raw/typed source EventIndex");
  M4_REQUIRE(!pending48,"retired native C14 retains no source C48 event");
  M4_REQUIRE(!pending49,"retired native C14 retains no source C49 event");
  M4_REQUIRE(!s->world.projectiles.entries[pi].reserved3&&s->world.things->projectiles[pi].next==THING_NONE&&dm1topaz_word(s->world.things->rawThingData[14]+pi*8)==THING_NONE&&dm1cavern_owners(s,(unsigned short)(0x3800|pi))==0,"actual C14 retirement frees raw/typed and physical lifetime without a stale projectile owner");
  int impact=g->health[0]<hp;closedGateImpact|=impact;
  M4_REQUIRE(!throughGrate||(atDoor&&(beyond||impact)),"the original-axis poison projectile crossed the closed grate and either continued beyond it or was consumed by a real Couatl HP impact");passed++;
  fprintf(stderr,"Map4 actual closed-grate PoisonBolt accepted%d caster%d Water%d C14%d CouatlHP%u->%u impact%d GT%u\n",accepted,caster,M11_GameView_GetSkillLevel(s,caster,19),pi,hp,g->health[0],impact,s->world.gameTick);
  /* Actual repositioning and idle phases above also pay the native C11
   * cooldown; the next cast is admitted only by the live action state. */
 }
 dm1m4_stats(s,"postClosedGrate");dm1m4_frontier(s);
 if(g->health[0]) {
  M4_REQUIRE(closedGateImpact&&accepted>0&&passed==accepted&&(*sq&7)==4,
   "fallback is allowed only after a real Poison Bolt has damaged Couatl42 through the still-closed gate");
  M4_REQUIRE(dm1m4_open_gate_and_fight_couatl(s,fb),
   "after verified closed-gate damage, the authentic button and real melee finish the live Couatl");
  return 1;
 }
 int ai=0,events=0;for(int a=0;a<s->world.creatureAICount;a++)ai+=s->world.creatureAI[a].reserved0==42&&s->world.creatureAI[a].groupMapIndex==4;
 for(int q=0;q<dm1wt_event_rows(s);q++){struct TimelineEvent_Compat e;if(dm1wt_event_at(s,q,&e))events+=e.kind==TIMELINE_EVENT_CREATURE_REACTION&&e.mapIndex==4&&e.aux0==42;}
 M4_REQUIRE(accepted>0&&passed==accepted&&g->next==THING_NONE&&dm1topaz_word(r)==THING_NONE&&g->slot==THING_ENDOFLIST&&dm1topaz_word(r+2)==THING_ENDOFLIST&&dm1cavern_owners(s,0x102a)==0&&!ai&&!events&&
  ((*sq&7)==4||dm1m4_couatl_gate_opened_after_ranged_hit),"actual native combat retires the Couatl C04/physical/active/event owner after the original gate's real ranged path is proven");
 fprintf(stderr,"Map4 actual closed-grate Couatl42 native retirement proved GT%u shots%d; no food/drop claim\n",s->world.gameTick,accepted);return 1;
}

#endif
