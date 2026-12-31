/* First natural PC34 map3 frontier. GROUP.C F0186/F0190 owns Rockpile
 * deaths/Boulder allocation; CLIKVIEW.C F0373/F0115 and PANEL.C F0349 own
 * actual pile pickup, finite waterskin charges and native food animation. */
#ifndef DM1_PC34_MAP3_FIRST_PLAY_ROUTE_REAL_H
#define DM1_PC34_MAP3_FIRST_PLAY_ROUTE_REAL_H
#define M3_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Map3 first play: %s at %d:(%d,%d,d%d) tick%u HP%u/%u/%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 0;}}while(0)
static unsigned char dm1m3_unused_junk[1024];
static int dm1m3_retired_spell=-1,dm1m3_last_spell=-1,dm1m3_dead29;
static unsigned char dm1m3_square(const M11_GameViewState *s,int x,int y)
{return s->world.dungeon->tiles[3].squareData[x*s->world.dungeon->maps[3].height+y];}
static int dm1m3_group(const M11_GameViewState *s,int x,int y)
{
 unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,3,x,y);
 for(int n=0;t!=THING_NONE&&t!=THING_ENDOFLIST&&n<64;n++,t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t))if(THING_GET_TYPE(t)==THING_TYPE_GROUP)return THING_GET_INDEX(t);
 return -1;
}
static int dm1m3_raw_group_cells(const M11_GameViewState *s,int gi)
{
 /* GROUP.C F0183 publishes the ACTIVE_GROUP source slot in current-map
  * C04 byte5; typed Cells retains its off-map packed representation. */
 if(!F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline)||s->world.partyMapIndex!=3)
  return s->world.things->groups[gi].cells;
 for(int i=0;i<s->world.creatureAICount;i++)if(s->world.creatureAI[i].reserved0==gi&&
  s->world.creatureAI[i].groupMapIndex==3&&s->world.pc34ActiveGroupSourceSlotValid[i]==1)
  return s->world.pc34ActiveGroupSourceSlot[i];
 return -1;
}
static int dm1m3_live(M11_GameViewState *s,int gi)
{
 const struct DungeonGroup_Compat *g=&s->world.things->groups[gi];const unsigned char *r=s->world.things->rawThingData[THING_TYPE_GROUP]+gi*16;
 int x,y;unsigned cells;
 M3_REQUIRE(g->health[0]>0&&locate_group(s,gi,&x,&y,&cells)==3&&dm1cavern_owners(s,(unsigned short)(0x1000|gi))==1&&
  dm1topaz_word(r)==g->next&&dm1topaz_word(r+2)==g->slot&&r[4]==g->creatureType&&r[5]==dm1m3_raw_group_cells(s,gi)&&((dm1topaz_word(r+14)>>5)&3)==g->count,
  "genuinely bypassed living group retains one map3 physical owner and exact raw/typed count, cells and possessions");
 for(int i=0;i<4;i++)M3_REQUIRE(dm1topaz_word(r+6+i*2)==g->health[i],"live disengagement preserves every source-owned creature HP word");
 return 1;
}
/* Read-only F0702 planning, followed by one real input. Replan against
 * actual C04 occupancy after every move; never install a projected pose. */
static int dm1m3_walk_one_policy(M11_GameViewState *s,int gx,int gy,int gd,int execute,int avoidAdjacent)
{
 enum{SIDE=32,N=SIDE*SIDE*4};
 static const int moves[6]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT,MOVE_TURN_RIGHT,MOVE_TURN_LEFT};
 static const M12_MenuInput commands[6]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_TURN_RIGHT,M12_MENU_INPUT_TURN_LEFT};
 int queue[N],previous[N],via[N],head=0,tail=0,goal=-1;
 M3_REQUIRE(s->world.party.mapIndex==3,"map3 planner operates only on the genuinely reached current map");
 /* Normal escape must observe current C04 positions after real gates.
  * Contact is a snapshot observation, never a promise of AI safety. */
 if(avoidAdjacent&&execute)
  M3_REQUIRE(dm1cavern_wait_step_gate(s),"normal handoff expires real gates before planning");
 unsigned char contact[SIDE][SIDE]={{0}};
 if(avoidAdjacent)for(int group=0;group<s->world.things->groupCount;group++) {
  int x,y;
  if(!s->world.things->groups[group].health[0]||locate_group(s,group,&x,&y,NULL)!=3)continue;
  for(int dx=-1;dx<=1;dx++)for(int dy=-1;dy<=1;dy++)
   if(abs(dx)+abs(dy)<=1&&x+dx>=0&&x+dx<SIDE&&y+dy>=0&&y+dy<SIDE)
    contact[x+dx][y+dy]=1;
 }
#define M3_NODE(x,y,d) (((((y)*SIDE)+(x))<<2)|((d)&3))
 int start=M3_NODE(s->world.party.mapX,s->world.party.mapY,s->world.party.direction);
 for(int i=0;i<N;i++)previous[i]=-2;
 previous[start]=-1;queue[tail++]=start;struct PartyState_Compat projected=s->world.party;
 while(head<tail){int node=queue[head++],d=node&3,x=(node>>2)%SIDE,y=(node>>7)%SIDE;
  if(x==gx&&y==gy&&d==gd){goal=node;break;}
  projected.mapX=x;projected.mapY=y;projected.direction=d;
  for(int k=0;k<6;k++){struct MovementResult_Compat r;
   /* All four translations are available: do not evade first-edge
    * contact checks by repeatedly turning before a future unsafe step.
    * At the actual goal coordinate, retain the final facing command. */
   if(avoidAdjacent&&node==start&&k>=4&&(x!=gx||y!=gy))continue;
   if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&projected,moves[k],&r)||r.newMapIndex!=3)continue;
   if(k<4){unsigned char sq=dm1m3_square(s,r.newMapX,r.newMapY);int e=sq>>5;
    if(e==DUNGEON_ELEMENT_STAIRS||(e==DUNGEON_ELEMENT_PIT&&(sq&8)&&!(sq&1))||
     (e==DUNGEON_ELEMENT_TELEPORTER&&(sq&8))||dm1m3_group(s,r.newMapX,r.newMapY)>=0)continue;}
   /* Only the first actual command is selected from this snapshot.
    * Future edges remain occupancy-only and are replanned next phase. */
   if(avoidAdjacent&&node==start&&contact[r.newMapX][r.newMapY])continue;
   int next=M3_NODE(r.newMapX,r.newMapY,r.newDirection);if(previous[next]==-2){previous[next]=node;via[next]=k;queue[tail++]=next;}
  }
 }
 if(goal<0)return 0;if(goal==start||!execute)return 1;
 while(previous[goal]!=start)goal=previous[goal];int k=via[goal];
 M3_REQUIRE(dm1cavern_wait_step_gate(s),"ordinary source movement gates expire through actual idle ticks");
 struct MovementResult_Compat expected;
 M3_REQUIRE(F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&s->world.party,moves[k],&expected),"chosen actual edge remains source-passable before its input");
 int beforeX=s->world.party.mapX,beforeY=s->world.party.mapY;
 M3_REQUIRE(dm1cavern_command(s,commands[k])&&dm1iron_party_alive(s),"actual input continues live map3 timers and AI");
 int reached=pose(s,3,expected.newMapX,expected.newMapY,expected.newDirection);
 int realBlock=!reached&&k<4&&s->world.party.mapX==beforeX&&s->world.party.mapY==beforeY&&
  s->lastDm1V1MovementPipelineResult.core.movementBlocked&&dm1m3_group(s,expected.newMapX,expected.newMapY)>=0;
 M3_REQUIRE(reached||realBlock,"actual movement reaches its pose or observes a genuine newly arrived C04 blocker");
#undef M3_NODE
 return 1;
}
static int dm1m3_walk_one(M11_GameViewState *s,int gx,int gy,int gd,int execute)
{
 return dm1m3_walk_one_policy(s,gx,gy,gd,execute,0);
}
static int dm1m3_c14(M11_GameViewState *s)
{
 if(dm1m3_last_spell<0)return 1;
 int i=dm1m3_last_spell;const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_PROJECTILE]+i*8;
 M3_REQUIRE(dm1topaz_word(raw)==s->world.things->projectiles[i].next,"observed real C14 raw/typed native lifetime remains synchronized");
 if(dm1topaz_word(raw)==THING_NONE){int events=0;int native=F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline);
  int rows=native?F0720c_TIMELINE_GetCapacity_Compat(&s->world.timeline):s->world.timeline.count;
  for(int e=0;e<rows;e++){struct TimelineEvent_Compat payload;struct DM1_Event_V1 source;
   if(native){if(!F0731_TIMELINE_NativeSlotLookup_Compat(&s->world.timeline,e,&source,&payload))continue;}
   else payload=s->world.timeline.events[e];
   events+=payload.kind==TIMELINE_EVENT_PROJECTILE_MOVE&&payload.aux0==i;}
  /* PROJEXPL.C F0215 frees C14 through Next; EventIndex remains stale. */
  M3_REQUIRE(!s->world.projectiles.entries[i].reserved3&&s->world.things->projectiles[i].eventIndex==dm1topaz_word(raw+6)&&
   dm1cavern_owners(s,(unsigned short)(0x3800|i))==0&&!events,"actual map3 Fireball retirement clears runtime, physical and C49 ownership while preserving source raw/typed fields");
  dm1m3_retired_spell=i;dm1m3_last_spell=-1;
  fprintf(stderr,"actual map3 C14 retirement slot%d owners0 C49none tick%u\n",i,s->world.gameTick);
 }
 return 1;
}
static int dm1m3_boulders(M11_GameViewState *s,int gi,int gx,int gy)
{
 int n=0;
 for(int i=0;i<s->world.things->junkCount-3;i++)if(dm1m3_unused_junk[i]){
  const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_JUNK]+i*4;if(dm1topaz_word(raw)==THING_NONE)continue;
  unsigned short t=(unsigned short)(0x2800|i);int floors=0,fx=-1,fy=-1;
  for(int x=0;x<32;x++)for(int y=0;y<32;y++)if(chain_has(s,3,x,y,t)){++floors;fx=x;fy=y;}
  M3_REQUIRE(s->world.things->junks[i].type==25&&dm1topaz_word(raw+2)==25&&dm1topaz_word(raw)==s->world.things->junks[i].next&&floors==1&&dm1cavern_owners(s,t)==1,
   "actual F0186 allocates each source Boulder from a genuinely raw/typed-free record into one map3 floor owner");
  ++n;fprintf(stderr,"actual map3 Rockpile%d Boulder%04x floor%d,%d priorTarget%d,%d rawNext%04x owners1 tick%u\n",gi,t,fx,fy,gx,gy,dm1topaz_word(raw),s->world.gameTick);
 }
 M3_REQUIRE(n>=1&&n<=2,"one genuine Rockpile death yields exactly the source-ranged mandatory/optional one or two Boulders");return 1;
}
static int dm1m3_fight(M11_GameViewState *s,unsigned char *fb,int gi,int goalX,int goalY,int goalDirection)
{
    (void)dm1retry_checkpoint(s,"at a map 3 group",8,1);
 static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
 struct DungeonGroup_Compat *g=&s->world.things->groups[gi];int initial=g->count+1,deaths=0;
 M3_REQUIRE(g->creatureType==7&&g->health[0]>0&&dm1m3_live(s,gi),"actual reachable map3 frontier belongs to a genuinely living original Rockpile");
 /* The DMWeb Rockpile census includes generator (03,07,23)(1): a
  * recycled native C04 is a new observed lifetime, not a seeded original.
  * Use the shared actual strike/retreat policy instead of spending spell
  * practice and full cooldown waits beside this live blocking creature. */
 if(s->world.party.mapIndex==3) {
  int kiteResolved=dm1fd_map3_rockpile_kite(s,fb,3,gi,goalX,goalY,&deaths);
  M3_REQUIRE(dm1iron_party_alive(s)&&dm1m3_c14(s)&&
             (kiteResolved||g->health[0]>0),
   "observed Rockpile either resolves through real Katana input or remains a live target for ordinary combat");
  if(g->health[0]) {
   M3_REQUIRE(dm1m3_live(s,gi),"the bounded real-input tactic retains the still-living Rockpile's unique C04 owner");
   if(dm1m3_walk_one(s,goalX,goalY,goalDirection,0)) return 1;
   fprintf(stderr,"actual map3 Rockpile%d remains a genuine live blocker HP%u at%u,%u; continue with ordinary source melee/spells\n",
       gi,g->health[0],s->world.party.mapX,s->world.party.mapY);
  }
  if(!g->health[0]) {
   const unsigned char *deadRaw=s->world.things->rawThingData[THING_TYPE_GROUP]+gi*16;
   M3_REQUIRE(deaths==initial&&g->next==THING_NONE&&dm1topaz_word(deadRaw)==THING_NONE&&
       dm1topaz_word(deadRaw+6)==0&&dm1cavern_owners(s,(unsigned short)(0x1000|gi))==0,
    "each actual Katana lethal receipt and source Boulder birth precedes complete native Rockpile retirement");
   if(gi==29)dm1m3_dead29=1;
   return 1;
  }
 }
 for(int turn=0;turn<512&&g->health[0];turn++){
  M3_REQUIRE(dm1iron_party_alive(s)&&dm1m3_c14(s),"all original champions and C14 lifetime owners survive real frontier combat");
  if(turn&&dm1m3_walk_one(s,goalX,goalY,goalDirection,0))return dm1m3_live(s,gi);
  int x,y;unsigned cells;M3_REQUIRE(locate_group(s,gi,&x,&y,&cells)==3,"target remains physically on the active source map");
  if(abs(s->world.party.mapX-x)+abs(s->world.party.mapY-y)!=1){int approached=0;
   for(int d=0;d<4&&!approached;d++){int ax=x-dx[d],ay=y-dy[d];if(ax>=0&&ay>=0&&ax<32&&ay<32&&dm1m3_walk_one(s,ax,ay,d,0))approached=dm1m3_walk_one(s,ax,ay,d,1);}
   M3_REQUIRE(approached,"an original unoccupied approach to the actual live Rockpile exists");continue;}
  int d=x>s->world.party.mapX?1:x<s->world.party.mapX?3:y>s->world.party.mapY?2:0;
  M3_REQUIRE(dm1cavern_face(s,d)&&dm1gem_formation(s,fb),"actual turns and source F0070 pointer formation face the real target while protecting the more wounded caster");
  int hurt=-1;for(int h=0;h<3;h++)if(s->world.party.champions[h].hp.current<s->world.party.champions[h].hp.maximum*3/4&&
   (hurt<0||s->world.party.champions[h].hp.current*s->world.party.champions[hurt].hp.maximum<s->world.party.champions[hurt].hp.current*s->world.party.champions[h].hp.maximum))hurt=h;
  if(hurt>=0&&s->world.things->potions[21].type==14)M3_REQUIRE(dm1cavern_drink_ready_vi(s,fb,hurt),"drink a genuinely prepared dose through the threatened actual recipient's mouth UI");
  memset(dm1m3_unused_junk,0,sizeof(dm1m3_unused_junk));
  for(int i=0;i<s->world.things->junkCount-3;i++)dm1m3_unused_junk[i]=s->world.things->junks[i].next==THING_NONE&&dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+i*4)==THING_NONE;
  int before=g->count+1;unsigned hp=g->health[0];
  int caster=s->world.party.champions[0].mana.current>=13&&!s->actionDisabledTicks[0]?0:s->world.party.champions[2].mana.current>=13&&!s->actionDisabledTicks[2]?2:-1;
  if(caster>=0){int freeNative=-1,freeRuntime=-1;for(int i=0;i<s->world.things->projectileCount&&freeNative<0;i++)if(dm1topaz_word(s->world.things->rawThingData[THING_TYPE_PROJECTILE]+i*8)==THING_NONE)freeNative=i;
   for(int i=0;i<PROJECTILE_LIST_CAPACITY&&freeRuntime<0;i++)if(!s->world.projectiles.entries[i].reserved3)freeRuntime=i;
   M3_REQUIRE(freeNative>=0&&freeNative==freeRuntime&&dm1copper_fireball_for_caster(s,fb,caster),"genuine map3 rune input follows exact native paid success/practice failure, XP and C14 allocation");
   if(dm1copper_last_cast_created){M3_REQUIRE(dm1copper_last_cast_projectile==freeNative,"actual accepted spell uses independently observed native/runtime first-free C14");
    if(dm1m3_retired_spell==freeNative)fprintf(stderr,"actual map3 C14 reuse slot%d tick%u\n",freeNative,s->world.gameTick);dm1m3_last_spell=freeNative;}
  }else if(s->actionDisabledTicks[1]){(void)M11_GameView_AdvanceIdleTick(s);continue;}
  else{int zx,zy,w,h;unsigned char actions[3];
   M3_REQUIRE(dm1iron_actor_can_reach(s)&&M11_GameView_GetV1ActionIconCellZone(1,&zx,&zy,&w,&h)&&dm1heal_click(s,fb,zx+w/2,zy+h/2)&&
    M11_GameView_GetActingChampionOrdinal(s)==2&&M11_GameView_GetActingActionIndices(s,actions)&&actions[0]==DM1_ACTION_SLASH&&
    M11_GameView_GetV1ActionMenuRowZone(0,&zx,&zy,&w,&h)&&dm1heal_click(s,fb,zx+w/2,zy+h/2)&&s->actionDisabledTicks[1]>0,
    "ordinary Katana action icon and source SLASH row really attack the adjacent Rockpile");}
  int after=g->health[0]?g->count+1:0;M3_REQUIRE(after<=before,"real combat never creates extra creatures");
  if(after<before){M3_REQUIRE(before-after==1&&dm1m3_boulders(s,gi,x,y),"each actual Rockpile death has separate source Boulder births");++deaths;}
  M3_REQUIRE(dm1m3_c14(s),"actual spell impact preserves exact C14 retirement");
  fprintf(stderr,"actual map3 fight group%d count%d->%d HP%u->%u party%u/%u/%u tick%u\n",gi,before,after,hp,g->health[0],s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.gameTick);
 }
 const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_GROUP]+gi*16;
 M3_REQUIRE(deaths==initial&&!g->health[0]&&g->next==THING_NONE&&dm1topaz_word(raw)==THING_NONE&&dm1topaz_word(raw+6)==0&&dm1cavern_owners(s,(unsigned short)(0x1000|gi))==0,
  "every original active Rockpile creature genuinely died and lost raw/typed native physical ownership");if(gi==29)dm1m3_dead29=1;return 1;
}
static int dm1m3_walk(M11_GameViewState *s,unsigned char *fb,int x,int y,int d)
{
 for(int step=0;step<512&&!pose(s,3,x,y,d);step++){
  M3_REQUIRE(dm1iron_party_alive(s),"live map3 route retains all original champions");
  if(dm1m3_walk_one(s,x,y,d,0)){M3_REQUIRE(dm1m3_walk_one(s,x,y,d,1),"replan each ordinary movement against current source C04 occupancy");continue;}
  int chosen=-1;for(int gi=0;gi<s->world.things->groupCount&&chosen<0;gi++)if(s->world.things->groups[gi].health[0]&&s->world.things->groups[gi].creatureType==7){int gx,gy;unsigned cells;
   if(locate_group(s,gi,&gx,&gy,&cells)==3&&abs(gx-s->world.party.mapX)+abs(gy-s->world.party.mapY)<=2)chosen=gi;}
  if(chosen<0&&s->world.things->groups[29].health[0])chosen=29;
  M3_REQUIRE(chosen>=0&&dm1m3_fight(s,fb,chosen,x,y,d),"actual reachable Rockpile frontier resolves through real combat or genuine living disengagement");
 }
 return pose(s,3,x,y,d);
}
/* Independent ordinary (not resting) I34 F0331 nutrition calculation.
 * CHAMPION.C:2334-2415: mana cost first, dynamic stamina cycles, food
 * and water contributions, including the negative nutrition branches. */
static int dm1m3_next_awake_food(const M11_GameViewState *s,int hero)
{
 const struct ChampionState_Compat *c=&s->world.party.champions[hero];
 unsigned t=s->world.gameTick+1;int criterion=(((t&128)+((t&256)>>2))+((t&64)<<2))>>2;
 int skill=M11_GameView_GetSkillLevel(s,hero,2)+M11_GameView_GetSkillLevel(s,hero,3);
 int stamina=c->stamina.current,food=c->food,water=c->water;
 if(c->mana.current<c->mana.maximum&&criterion<c->attributes[CHAMPION_ATTR_WISDOM]+skill) {
  int gain=(c->mana.maximum/40)+1,cost=16-skill;if(cost<7)cost=7;
  stamina-=gain*cost;if(stamina<0)stamina=0;
 }
 int cycles=4,magnitude=c->stamina.maximum;while(stamina<(magnitude>>=1))cycles+=2;
 int amount=(c->stamina.maximum>>8)-1;if(amount<1)amount=1;if(amount>6)amount=6;
 unsigned delay=t-s->lastPartyMovementTick;if(delay>80){++amount;if(delay>250)++amount;}
 int loss=0;do {int above=cycles<=4;
  if(food < -512){if(above){loss+=amount;food-=2;}}
  else {if(food>=0)loss-=amount;food-=above?2:cycles>>1;}
  if(water < -512){if(above){loss+=amount;water--;}}
  else {if(water>=0)loss-=amount;water-=above?1:cycles>>2;}
 }
 while(--cycles&&stamina-loss<c->stamina.maximum);
 if(food < -1024)food=-1024;
 return food;
}
static int dm1m3_consume_supplies(M11_GameViewState *s,unsigned char *fb)
{
 M3_REQUIRE(dm1gem_retrieve(s,fb,0x282a),"retrieve the one genuinely picked full skin through ordinary inventory UI");
 unsigned short skin=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);unsigned char *raw=s->world.things->rawThingData[THING_TYPE_JUNK]+42*4;
 M3_REQUIRE((skin&0x3fff)==0x282a&&s->world.things->junks[42].type==1&&s->world.things->junks[42].chargeCount==3&&dm1topaz_word(raw+2)==0xc081,
  "actual source skin begins this finite-use transaction with exactly three raw/typed charges");
 unsigned payload=dm1topaz_word(raw+2)&0x3fff;
 for(int charge=3;charge>0;charge--){int recipient=0;for(int h=1;h<3;h++)if(s->world.party.champions[h].water<s->world.party.champions[recipient].water)recipient=h;
  M3_REQUIRE(dm1heal_open_inventory(s,fb,recipient),"ordinary inventory selects the actual driest living water recipient");
  int before[3];for(int h=0;h<3;h++)before[h]=s->world.party.champions[h].water;
  int leader=s->world.party.activeChampionIndex,weight=0;unsigned load=s->world.party.champions[leader].load;
  M3_REQUIRE(dm1_v1_dungeon_get_object_weight_f0140_pc34(s->world.things,skin,&weight)&&weight==3+2*charge,
   "source F0140 full-skin weight is base3 plus2 per actual remaining charge");
  M11_GameView_Draw(s,fb,320,200);uint32_t tick=s->world.gameTick,rng=s->world.masterRng.seed;
  M3_REQUIRE(M11_GameView_HandlePointerButton(s,64,54,M11_DM1_MOUSE_MASK_LEFT)!=M11_GAME_INPUT_IGNORED,"real mouth pointer input drinks one finite charge");
  (void)M11_GameView_HandlePointerButtonRelease(s,64,54,M11_DM1_MOUSE_MASK_LEFT);
  int expected=before[recipient]+800;if(expected>2048)expected=2048;
  for(int h=0;h<3;h++)M3_REQUIRE(s->world.party.champions[h].water==(h==recipient?expected:before[h]),"native source water+800 cap2048 changes only the actually selected champion");
  int afterWeight=0;
  M3_REQUIRE(s->world.things->junks[42].chargeCount==charge-1&&dm1topaz_word(raw+2)==(payload|((unsigned)(charge-1)<<14))&&
   dm1topaz_word(raw)==s->world.things->junks[42].next&&dm1_v1_dungeon_get_object_weight_f0140_pc34(s->world.things,skin,&afterWeight)&&afterWeight==weight-2&&
   s->world.party.champions[leader].load==load-2&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==skin&&dm1cavern_owners(s,skin)==1&&
   s->world.gameTick==tick&&s->world.masterRng.seed==rng&&s->audioState.lastSoundIndex==DM1_SND_SWALLOW,
   "one actual charge preserves the original skin lifetime/payload while raw charge, source weight, leader load and swallow match exactly without GT/RNG changes");
  fprintf(stderr,"actual map3 skin hero%d water%d->%d charges%d->%d weight%d->%d leader%d load%u->%u tick%u\n",recipient,before[recipient],expected,charge,charge-1,weight,afterWeight,leader,load,s->world.party.champions[leader].load,tick);
  M3_REQUIRE(dm1heal_close_inventory(s,fb,recipient),"ordinary inventory close retains the actual partially filled skin cursor");
 }
 int recipient=0,water[3];for(int h=0;h<3;h++)water[h]=s->world.party.champions[h].water;
 M3_REQUIRE(dm1heal_open_inventory(s,fb,recipient),"select actual inventory for a genuine fourth empty-skin mouth attempt");
 M11_GameView_Draw(s,fb,320,200);uint32_t tick=s->world.gameTick,rng=s->world.masterRng.seed;
 int queued=s->audioState.queuedSampleCount,leader=s->world.party.activeChampionIndex;unsigned load=s->world.party.champions[leader].load;
 (void)M11_GameView_HandlePointerButton(s,64,54,M11_DM1_MOUSE_MASK_LEFT);
 (void)M11_GameView_HandlePointerButtonRelease(s,64,54,M11_DM1_MOUSE_MASK_LEFT);
 M3_REQUIRE(!s->world.things->junks[42].chargeCount&&dm1topaz_word(raw+2)==0x0081&&
  s->audioState.queuedSampleCount==queued&&s->world.party.champions[leader].load==load&&s->world.gameTick==tick&&s->world.masterRng.seed==rng&&
  DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==skin&&dm1cavern_owners(s,skin)==1,
  "source empty-skin rejection is finite: no fourth water/load/charge/audio/GT/RNG transaction or duplicate owner");
 for(int h=0;h<3;h++)M3_REQUIRE(s->world.party.champions[h].water==water[h],"empty skin grants no water to any real champion");
 M3_REQUIRE(dm1heal_close_inventory(s,fb,recipient)&&dm1gem_store(s,fb),"same genuinely empty skin returns through ordinary inventory storage");
 M3_REQUIRE(dm1gem_retrieve(s,fb,0xa887),"retrieve only the original newly picked Cheese through normal inventory UI");
 unsigned short cheese=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);unsigned char *cheeseRaw=s->world.things->rawThingData[THING_TYPE_JUNK]+135*4;
 unsigned char cheesePayload[2];memcpy(cheesePayload,cheeseRaw+2,2);
 recipient=0;for(int h=1;h<3;h++)if(s->world.party.champions[h].food<s->world.party.champions[recipient].food)recipient=h;
 M3_REQUIRE((cheese&0x3fff)==0x2887&&s->world.things->junks[135].type==32&&dm1topaz_word(cheeseRaw+2)==0x00a0&&
  M11_GameView_GetObjectIconIndexForThing(s,cheese)==171&&dm1heal_open_inventory(s,fb,recipient),"actual original Cheese subtype32/icon171 is offered to the genuinely hungriest champion");
 int foods[3];for(int h=0;h<3;h++)foods[h]=s->world.party.champions[h].food;
 leader=s->world.party.activeChampionIndex;load=s->world.party.champions[leader].load;
 int cheeseWeight=0;M3_REQUIRE(dm1_v1_dungeon_get_object_weight_f0140_pc34(s->world.things,cheese,&cheeseWeight)&&cheeseWeight==8,"original Cheese source weight is exactly8");
 M11_GameView_Draw(s,fb,320,200);tick=s->world.gameTick;rng=s->world.masterRng.seed;queued=s->audioState.queuedSampleCount;
 unsigned completed=s->v1FoodCompletionCount;int sampleCount=s->audioState.originalSounds[DM1_SND_SWALLOW].sampleCount;
 M3_REQUIRE(M11_GameView_HandlePointerButton(s,64,54,M11_DM1_MOUSE_MASK_LEFT)!=M11_GAME_INPUT_IGNORED,"actual selected champion mouth consumes the one genuine Cheese");
 (void)M11_GameView_HandlePointerButtonRelease(s,64,54,M11_DM1_MOUSE_MASK_LEFT);
 M3_REQUIRE(s->v1FoodCommandPending&&s->v1MouthAnimationFrameCount==4&&s->v1FoodCompletionCount==completed&&s->audioState.queuedSampleCount==queued,
  "native synchronous food command starts its four real frames without an early swallow");
 int blanks=0,presentations=0;
 while(s->v1FoodCommandPending&&blanks<40){M11_GameView_Draw(s,fb,320,200);
  if(s->v1FoodAwaitingPresentation){M3_REQUIRE(M11_GameView_AcknowledgeFoodPresentation(s,s->v1FoodPresentationSerial),"host acknowledges only the exact actually drawn native food frame");++presentations;}
  (void)M11_GameView_AdvanceFoodSourceVblank(s);++blanks;
 }
 int expected=foods[recipient]+820;if(expected>2048)expected=2048;
 fprintf(stderr,"actual map3 Cheese pending%d blanks%d/%u frames%d completed%u->%u sound%d samples%d->%d+%d food%d->%d expected%d load%u->%u tick%u->%u rng%d hand%04x owners%d next%04x raw%04x\n",
  s->v1FoodCommandPending,blanks,s->v1FoodVblankHzNumerator,presentations,completed,s->v1FoodCompletionCount,s->audioState.lastSoundIndex,queued,s->audioState.queuedSampleCount,sampleCount,
  foods[recipient],s->world.party.champions[recipient].food,expected,load,s->world.party.champions[leader].load,tick,s->world.gameTick,s->world.masterRng.seed==rng,
  DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s),dm1cavern_owners(s,cheese),s->world.things->junks[135].next,dm1topaz_word(cheeseRaw));
 M3_REQUIRE(!s->v1FoodCommandPending&&blanks==(s->v1FoodVblankHzNumerator==25175000u?36:32)&&presentations==4&&s->v1FoodCompletionCount==completed+1&&
  s->audioState.lastSoundIndex==DM1_SND_SWALLOW&&s->audioState.queuedSampleCount==queued+(s->audioState.sdlStream?sampleCount:0)&&
  s->world.party.champions[recipient].food==expected&&s->world.party.champions[leader].load==load-8&&
  s->world.gameTick==tick&&s->world.masterRng.seed==rng&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
  dm1cavern_owners(s,cheese)==0&&s->world.things->junks[135].next==THING_NONE&&dm1topaz_word(cheeseRaw)==THING_NONE&&memcmp(cheesePayload,cheeseRaw+2,2)==0,
  "Cheese grants exact native820/cap2048, source load-8, four presented eight-blank frames (plus PC palette edges), exactly one C08 and complete raw/typed lifetime retirement without GT/RNG changes");
 for(int h=0;h<3;h++)if(h!=recipient)M3_REQUIRE(s->world.party.champions[h].food==foods[h],"only the actual selected recipient gains Cheese nutrition");
 M3_REQUIRE(dm1heal_close_inventory(s,fb,recipient),"ordinary inventory close resumes actual gameplay after completed Cheese presentation");
 fprintf(stderr,"actual map3 Cheese hero%d food%d->%d gain820 load-8 frames%d blanks%d C08once tick%u\n",recipient,foods[recipient],expected,presentations,blanks,tick);
 /* CHAMPION.C F0331:2334-2415, ordinary cadence64. Check both healthy
  * and negative-food branches against the same source calculation. */
 int nutritionTickSeen=0;
 for(int wait=0;wait<64&&!nutritionTickSeen;wait++) {
  unsigned next=s->world.gameTick+1;int expectedFood[3],beforeFood[3];
  M3_REQUIRE(!s->resting&&!s->world.partyIsResting,"following source nutrition check uses genuine awake non-rest cadence64");
  for(int h=0;h<3;h++) {
   const struct ChampionState_Compat *c=&s->world.party.champions[h];
   beforeFood[h]=c->food;expectedFood[h]=(next&63)?beforeFood[h]:dm1m3_next_awake_food(s,h);
  }
  M3_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&s->world.gameTick==next&&dm1iron_party_alive(s),
   "one actual idle completes END(T), native timeline/AI, GT increment and the source periodic phase");
  for(int h=0;h<3;h++)M3_REQUIRE(s->world.party.champions[h].food==expectedFood[h],
   "awake native CHAMPIONFood stays unchanged off cadence and follows exact source stamina-cycle nutrition at GT divisible64");
  if(!(next&63)){nutritionTickSeen=1;M3_REQUIRE(expectedFood[recipient]<beforeFood[recipient],"the following genuine F0331 consumes the actual newly eaten Cheese nutrition");
   fprintf(stderr,"actual map3 post-Cheese F0331 hero%d nativeFood%d->%d awakeGT%u cadence64\n",recipient,beforeFood[recipient],expectedFood[recipient],next);}
 }
 M3_REQUIRE(nutritionTickSeen,"bounded real idle reaches the following original non-rest nutrition phase");
 return 1;
}
static int dm1m3_normal_apple_recovery(M11_GameViewState *s,unsigned char *fb)
{
 /* A recovered party can retain the real Apple when its native food
  * and stamina already satisfy the first approach's recovery targets. */
 if(s->world.party.champions[2].food>=0&&s->world.party.champions[2].stamina.current>=100&&
    s->world.party.champions[0].stamina.current>=200)
  return dm1cavern_owners(s,0x28ea)==1;
 unsigned char *raw=s->world.things->rawThingData[THING_TYPE_JUNK]+234*4;
 M3_REQUIRE(dm1gem_retrieve(s,fb,0x28ea)&&s->world.party.champions[2].food<0&&
  dm1cavern_owners(s,0x28ea)==1,"the carried original Apple remains available at normal map3 arrival");
 int before=s->world.party.champions[2].food;
 M3_REQUIRE(dm1heal_open_inventory(s,fb,2),"ordinary UI selects the exhausted recipient");
 M11_GameView_Draw(s,fb,320,200);
 M3_REQUIRE(M11_GameView_HandlePointerButton(s,64,54,M11_DM1_MOUSE_MASK_LEFT)!=M11_GAME_INPUT_IGNORED,
  "the actual Apple enters the native mouth transaction");
 (void)M11_GameView_HandlePointerButtonRelease(s,64,54,M11_DM1_MOUSE_MASK_LEFT);
 for(int blank=0;blank<40&&s->v1FoodCommandPending;blank++){
  M11_GameView_Draw(s,fb,320,200);
  if(s->v1FoodAwaitingPresentation)
   M3_REQUIRE(M11_GameView_AcknowledgeFoodPresentation(s,s->v1FoodPresentationSerial),
    "acknowledge the genuinely presented food frame");
  (void)M11_GameView_AdvanceFoodSourceVblank(s);
 }
 M3_REQUIRE(!s->v1FoodCommandPending&&s->world.party.champions[2].food==before+500&&
  dm1cavern_owners(s,0x28ea)==0&&dm1topaz_word(raw)==THING_NONE&&
  s->world.things->junks[234].next==THING_NONE&&dm1heal_close_inventory(s,fb,2),
  "original Apple grants exactly 500 food and retires its native owner");
 M3_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&s->resting,
  "ordinary rest begins after the real meal");
 for(int tick=0;tick<1024&&s->resting&&
     (s->world.party.champions[2].stamina.current<100||s->world.party.champions[0].stamina.current<200);tick++)
  M3_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s),
   "native rest ticks preserve the living original party");
 M3_REQUIRE(s->resting&&s->world.party.champions[2].stamina.current>=100&&s->world.party.champions[0].stamina.current>=200&&
  M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&
  !s->resting&&pose(s,3,30,31,0),"the actual map3 party wakes with usable recovered stamina");
 return 1;
}
static int dm1_pc34_map3_first_play_route_real(M11_GameViewState *s,unsigned char *fb)
{
 M3_REQUIRE(pose(s,3,30,31,0)&&dm1iron_party_alive(s)&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,"resume actual map3 stair arrival with living original party and empty cursor");
 struct DungeonGroup_Compat *guard=&s->world.things->groups[29];const unsigned char *gr=s->world.things->rawThingData[THING_TYPE_GROUP]+29*16;
 M3_REQUIRE(chain_has(s,3,26,28,0x101d)&&guard->creatureType==7&&guard->count==0&&guard->health[0]==132&&guard->slot==THING_ENDOFLIST&&
  dm1topaz_word(gr)==THING_ENDOFLIST&&dm1topaz_word(gr+2)==THING_ENDOFLIST&&gr[4]==7&&
  gr[5]==dm1m3_raw_group_cells(s,29)&&dm1topaz_word(gr+6)==132&&dm1cavern_owners(s,0x101d)==1,
  "actual original single Rockpile29 begins at its raw/typed source location and HP132 before any new map3 input");
 if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")) {
  M3_REQUIRE(dm1m3_normal_apple_recovery(s,fb),
   "normal-resource first supply approach consumes only the carried original Apple");
 }
 unsigned short carried[3*CHAMPION_SLOT_COUNT];int carriedCount=0;for(int h=0;h<3;h++)for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++)if(s->world.party.champions[h].inventory[slot]!=THING_NONE)carried[carriedCount++]=s->world.party.champions[h].inventory[slot];
 static const int route[][3]={{30,30,3},{26,30,0},{26,29,0},{26,28,3},{24,28,2},{24,31,3}};
 for(int i=0;i<6;i++)M3_REQUIRE(dm1m3_walk(s,fb,route[i][0],route[i][1],route[i][2]),"original map3 corridor edges follow live physical frontier movement");
 M3_REQUIRE(F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,3,23,31)==0x141e&&
  dm1topaz_word(s->world.things->rawThingData[THING_TYPE_WEAPON]+30*4)==0x282a&&dm1topaz_word(s->world.things->rawThingData[THING_TYPE_WEAPON]+30*4+2)==0x0092&&
  dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+42*4)==0xa887&&dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+42*4+2)==0xc081&&
  dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+135*4)==THING_ENDOFLIST&&dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+135*4+2)==0x00a0,
  "authentic source supply pile remains exactly Axe141e/full skin282a/Cheesea887 before ordinary pickup");
 static const unsigned short supplies[3]={0x141e,0x282a,0xa887};unsigned char payloads[3][2];int taken[3]={0,0,0};
 for(int i=0;i<3;i++){unsigned short t=supplies[i];memcpy(payloads[i],s->world.things->rawThingData[THING_GET_TYPE(t)]+THING_GET_INDEX(t)*4+2,2);M3_REQUIRE(dm1cavern_owners(s,t)==1,"each original resupply item starts uniquely floor-owned");}
 for(int item=0;item<3;item++){M11_Dm1FloorItemHostPresentationReceipt r;M11_GameView_Draw(s,fb,320,200);M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
  M3_REQUIRE(r.valid&&r.floorItemLane&&dm1heal_click(s,fb,r.destinationX+r.destinationW/2,r.destinationY+r.destinationH/2),"actual F0115 rendered pile provides the genuine source pickup rectangle");
  unsigned short picked=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);int known=-1;for(int i=0;i<3;i++)if((picked&0x3fff)==(supplies[i]&0x3fff))known=i;
  M3_REQUIRE(known>=0&&!taken[known]&&!chain_has(s,3,23,31,picked)&&dm1cavern_owners(s,picked)==1&&
   memcmp(payloads[known],s->world.things->rawThingData[THING_GET_TYPE(picked)]+THING_GET_INDEX(picked)*4+2,2)==0&&dm1gem_store(s,fb),
   "actual censused pile item transfers floor-to-cursor-to-backpack uniquely with unchanged source payload");taken[known]=1;
 }
 M3_REQUIRE(taken[0]&&taken[1]&&taken[2]&&dm1_v1_dungeon_get_object_type_pc34(s->world.things,0x141e)==42&&s->world.things->junks[42].chargeCount==3,
  "genuine Axe canonical42 and actual three-charge waterskin were obtained without replacing existing gear");
 M3_REQUIRE(dm1m3_consume_supplies(s,fb),"actual finite skin and original Cheese consumption follow source UI, weight, owner and animation contracts");
 for(int i=0;i<carriedCount;i++)M3_REQUIRE(dm1cavern_owners(s,carried[i])==1,"every original carried gear/flask/chest lifetime remains uniquely owned after actual map3 play");
 M3_REQUIRE(chain_has(s,2,17,4,0x1462)&&dm1cavern_owners(s,0x1462)==1&&dm1cavern_owners(s,0x28fe)==1&&dm1m3_c14(s),"legitimate left-behind Star, original Ra and actual native spell lifetimes remain preserved");
 if(!dm1m3_dead29){M3_REQUIRE(dm1m3_live(s,29),"a genuinely bypassed Rockpile29 retains its exact living source lifetime without a kill claim");
  int gx,gy;unsigned cells;M3_REQUIRE(locate_group(s,29,&gx,&gy,&cells)==3,"preserved living Rockpile has a real current map3 position");
  fprintf(stderr,"actual map3 living Rockpile29 %d,%d cells%02x count%u HP%u rawTypedOwners1 noKillClaim\n",gx,gy,cells,guard->count+1,guard->health[0]);}
 fprintf(stderr,"actual map3 first supply endpoint24,31W tick%u HP%u/%u/%u Axe141e/emptySkin282a owners1 Cheesea887consumed Rockpile29dead%d\n",s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,dm1m3_dead29);
 return 1;
}
#undef M3_REQUIRE
#endif
