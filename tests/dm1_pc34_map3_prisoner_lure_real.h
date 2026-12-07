/* Actual sight contact and bounded two-square live leash. No creature
 * pose, target, HP, RNG or timer is installed by this navigation helper.
 * The six loop cells and northern corridors are original map3 floors. */
#ifndef DM1_PC34_MAP3_PRISONER_LURE_REAL_H
#define DM1_PC34_MAP3_PRISONER_LURE_REAL_H
static int dm1prisoner_lured_group=-1;
#define ANTIVENIN_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Prisoner antivenin: %s T%u\n",m,s->world.gameTick);return 0;}}while(0)
/* MENU.C:44-49,72 / F0399 / F0411-F0412: Lo Vi Bro costs1+3+7,
 * creates type10 in the caster's real flask, and retains paid source time. */
static int dm1prisoner_prepare_antivenin(M11_GameViewState *s,unsigned char *fb)
{
 int slot=-1;
 unsigned short flask=THING_NONE;
 for(int i=0;i<CHAMPION_SLOT_COUNT;i++){
  unsigned short t=s->world.party.champions[2].inventory[i];
  if(t!=THING_NONE&&(t&0x3fff)==0x2015){slot=i;flask=t;break;}
 }
 unsigned mana=s->world.party.champions[2].mana.current;
 int skill=M11_GameView_GetSkillLevel(s,2,13);
 fprintf(stderr,"PRISONER antivenin resources caster2 mana%u healing%d flaskSlot%d T%u\n",mana,skill,slot,s->world.gameTick);
 ANTIVENIN_REQUIRE(slot>=0&&s->world.things->potions[21].type==20&&mana>=11&&skill>=2&&
  dm1cavern_owners(s,flask)==1&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,
  "original empty flask, actual Healing skill and finite mana admit Lo Vi Bro");
 unsigned short hand=s->world.party.champions[2].inventory[CHAMPION_SLOT_ACTION_HAND];
 if(slot!=CHAMPION_SLOT_ACTION_HAND){
  ANTIVENIN_REQUIRE(dm1heal_open_inventory(s,fb,2)&&dm1heal_click_slot(s,fb,slot)&&
   DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==flask&&dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND)&&
   DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==hand,"actual inventory equips WUUF's original empty flask");
  if(hand!=THING_NONE)ANTIVENIN_REQUIRE(dm1heal_click_slot(s,fb,slot)&&
   DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,"original action-hand object uses the vacated flask slot");
 }
 ANTIVENIN_REQUIRE(dm1heal_close_inventory(s,fb,2)&&s->world.party.champions[2].inventory[CHAMPION_SLOT_ACTION_HAND]==flask,
  "the real caster action hand owns the original flask");
 if(!s->spellPanelOpen)ANTIVENIN_REQUIRE(dm1heal_click(s,fb,319,74),"open original rune panel");
 if(s->dm1SpellCasting.magicCasterIndex!=2)ANTIVENIN_REQUIRE(dm1heal_click(s,fb,295,43)&&
  s->dm1SpellCasting.magicCasterIndex==2,"actual caster tab selects WUUF");
 ANTIVENIN_REQUIRE(s->spellBuffer.runeCount==0&&dm1heal_click(s,fb,236,52)&&
  s->world.party.champions[2].mana.current==mana-1&&dm1heal_click(s,fb,250,52)&&
  s->world.party.champions[2].mana.current==mana-4&&dm1heal_click(s,fb,292,52)&&
  s->world.party.champions[2].mana.current==mana-11&&dm1heal_click(s,fb,250,68)&&
  s->spellBuffer.runeCount==0&&s->world.things->potions[21].type==10&&
  s->world.things->potions[21].power>=40&&s->world.things->potions[21].power<=55,
  "real Lo Vi Bro pays exact rune costs and creates a source-bounded native antivenin");
 if(slot!=CHAMPION_SLOT_ACTION_HAND){
  ANTIVENIN_REQUIRE(dm1heal_open_inventory(s,fb,2)&&dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND)&&
   DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==flask&&dm1heal_click_slot(s,fb,slot)&&
   DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==hand,"prepared original flask returns to its carried slot");
  if(hand!=THING_NONE)ANTIVENIN_REQUIRE(dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND)&&
   DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,"restore WUUF's original action-hand object");
 }
 ANTIVENIN_REQUIRE(dm1heal_close_inventory(s,fb,2)&&dm1wt_poison(s)&&dm1cavern_owners(s,flask)==1&&
  s->world.party.champions[2].inventory[slot]==flask&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,
  "paid casting time preserves living original champions, native poison and unique flask ownership");
 fprintf(stderr,"PRISONER actual Lo Vi Bro caster2 mana%u->%u power%u T%u\n",mana,s->world.party.champions[2].mana.current,s->world.things->potions[21].power,s->world.gameTick);
 return 1;
}
/* PANEL.C F0349:1872-1873 / CHAMPION.C F0323:1970-1988: actual mouth
 * input cancels only the recipient's native C75 chains, without time/RNG. */
static int dm1prisoner_drink_antivenin(M11_GameViewState *s,unsigned char *fb,int recipient)
{
 int slot=-1;unsigned short flask=THING_NONE;
 for(int i=0;i<CHAMPION_SLOT_COUNT;i++){
  unsigned short t=s->world.party.champions[2].inventory[i];
  if(t!=THING_NONE&&(t&0x3fff)==0x2015){slot=i;flask=t;break;}
 }
 ANTIVENIN_REQUIRE(slot>=0&&s->world.things->potions[21].type==10&&dm1cavern_owners(s,flask)==1,
  "the original carried flask contains the genuinely brewed antivenin");
 unsigned hp[3],poison[3];
 for(int h=0;h<3;h++){hp[h]=s->world.party.champions[h].hp.current;poison[h]=s->world.lifecycle.champions[h].poisonEventCount;}
 uint32_t tick=s->world.gameTick,rng=s->world.masterRng.seed;
 ANTIVENIN_REQUIRE(dm1heal_open_inventory(s,fb,2)&&dm1heal_click_slot(s,fb,slot)&&
  DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==flask&&dm1heal_open_inventory(s,fb,recipient)&&
  dm1heal_click(s,fb,64,54)&&s->world.things->potions[21].type==20&&
  !s->world.party.champions[recipient].poisonDose&&!s->world.lifecycle.champions[recipient].poisonEventCount,
  "the actual recipient mouth invokes native F0323 and retains the original empty flask");
 for(int h=0;h<3;h++)ANTIVENIN_REQUIRE(s->world.party.champions[h].hp.current==hp[h]&&
  (h==recipient||s->world.lifecycle.champions[h].poisonEventCount==poison[h]),
  "native antivenin adds no HP and preserves other recipients' poison counts");
 ANTIVENIN_REQUIRE(dm1heal_open_inventory(s,fb,2)&&dm1heal_click_slot(s,fb,slot)&&dm1heal_close_inventory(s,fb,2)&&
  s->world.party.champions[2].inventory[slot]==flask&&dm1cavern_owners(s,flask)==1&&
  DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&s->world.gameTick==tick&&
  s->world.masterRng.seed==rng&&dm1wt_poison(s),
  "original-flask restoration preserves time/RNG and native C75 ownership census");
 fprintf(stderr,"PRISONER actual antivenin recipient%d C75count%u->0 HP%u unchanged T%u\n",recipient,poison[recipient],hp[recipient],tick);
 return 1;
}
#undef ANTIVENIN_REQUIRE


/* Verified candidate decisions retain all four released two-Worm groups.
 * These read-only source-owner guards reject any actual death; this route
 * does not claim or accept fixed-drop/retirement combat outcomes. */
static int dm1prisoner_all_live(M11_GameViewState *s)
{
 static const int residents[4]={33,34,36,37};
 for(int n=0;n<4;n++){
  int gi=residents[n];
  if(gi>=s->world.things->groupCount||!dm1m3_live(s,gi))return 0;
  const struct DungeonGroup_Compat *g=s->world.things->groups+gi;
  const unsigned char *raw=s->world.things->rawThingData[4]+gi*16;
  if(g->creatureType!=15||g->count!=1||((dm1topaz_word(raw+14)>>5)&3)!=1||
     !g->health[0]||!g->health[1])return 0;
 }
 return 1;
}
static int dm1prisoner_clear_blocker(M11_GameViewState *s,unsigned char *fb,int gi)
{
 if(gi!=36||gi>=s->world.things->groupCount||!dm1prisoner_all_live(s))return 0;
 struct DungeonGroup_Compat *g=s->world.things->groups+gi;
 if(g->creatureType!=15||g->count!=1||g->slot!=THING_ENDOFLIST||
    dm1topaz_word(s->world.things->rawThingData[4]+gi*16+2)!=THING_ENDOFLIST)return 0;
 if((s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]&0x3fff)!=(dm1g3_original_katana&0x3fff)||
    dm1cavern_owners(s,dm1g3_original_katana)!=1||dm1cavern_owners(s,0x141e)!=1)return 0;
 for(int turn=0;turn<512&&g->health[0];turn++){
  if(!dm1wt_poison(s)||!dm1prisoner_all_live(s))return 0;
  /* A living escape is sufficient; do not pursue a displaced blocker. */
  if(turn&&dm1m3_walk_one(s,6,6,1,0))return dm1prisoner_all_live(s);
  int before=g->count+1,gx=-1,gy=-1;unsigned cells;
  if(locate_group(s,gi,&gx,&gy,&cells)!=3)return 0;
  int distance=abs(gx-s->world.party.mapX)+abs(gy-s->world.party.mapY);
  if(distance!=1){
   /* Real gate ticks can move the group. Re-read its actual owner before
    * choosing one ordinary edge toward an empty adjacent target pose. */
   if(!dm1cavern_wait_step_gate(s)||!dm1wt_poison(s)||!dm1prisoner_all_live(s))return 0;
   if(g->health[0]){
    if(!dm1m3_live(s,gi)||locate_group(s,gi,&gx,&gy,&cells)!=3)return 0;
    int freshDistance=abs(gx-s->world.party.mapX)+abs(gy-s->world.party.mapY);
    if(freshDistance>1&&!dm1m3_walk_one(s,6,6,1,0)){
     static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
     int approached=0;
     for(int d=0;d<4&&!approached;d++){
      int ax=gx-dx[d],ay=gy-dy[d];
      if(ax<0||ay<0||ax>=s->world.dungeon->maps[3].width||ay>=s->world.dungeon->maps[3].height||
         dm1m3_group(s,ax,ay)>=0)continue;
      if(dm1m3_walk_one(s,ax,ay,d,0))approached=dm1m3_walk_one(s,ax,ay,d,1);
     }
     /* A genuinely blocked approach remains a real idle/replan decision,
      * never an installed party position or an asserted successful move. */
     if(!approached&&M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)return 0;
    }
   }
  }else{
   int d=gx>s->world.party.mapX?1:gx<s->world.party.mapX?3:gy>s->world.party.mapY?2:0;
   if(!dm1cavern_face(s,d)||!dm1gem_formation(s,fb)||!dm1wt_poison(s)||!dm1prisoner_all_live(s))return 0;
   for(int hero=0;hero<3;hero++)if(s->world.party.champions[hero].hp.current<s->world.party.champions[hero].hp.maximum/2&&
     s->world.things->potions[21].type==14)if(!dm1cavern_drink_ready_vi(s,fb,hero))return 0;
   int caster=dm1m3_last_spell<0&&s->world.party.champions[0].mana.current>=13&&!s->actionDisabledTicks[0]?0:
    dm1m3_last_spell<0&&s->world.party.champions[2].mana.current>=13&&!s->actionDisabledTicks[2]?2:-1;
   if(caster>=0){
    int native=-1,runtime=-1;
    for(int j=0;j<s->world.things->projectileCount&&native<0;j++)if(dm1topaz_word(s->world.things->rawThingData[14]+8*j)==THING_NONE)native=j;
    for(int j=0;j<PROJECTILE_LIST_CAPACITY&&runtime<0;j++)if(!s->world.projectiles.entries[j].reserved3)runtime=j;
    if(native<0||native!=runtime||!dm1copper_fireball_for_caster(s,fb,caster))return 0;
    if(dm1copper_last_cast_created){if(dm1copper_last_cast_projectile!=native)return 0;dm1m3_last_spell=native;}
   }else if(!s->actionDisabledTicks[1]){
    int x,y,w,h;unsigned char actions[3];
    if(!dm1iron_actor_can_reach(s)||!M11_GameView_GetV1ActionIconCellZone(1,&x,&y,&w,&h)||
       !dm1heal_click(s,fb,x+w/2,y+h/2)||M11_GameView_GetActingChampionOrdinal(s)!=2||
       !M11_GameView_GetActingActionIndices(s,actions)||actions[0]!=DM1_ACTION_SLASH||
       !M11_GameView_GetV1ActionMenuRowZone(0,&x,&y,&w,&h)||!dm1heal_click(s,fb,x+w/2,y+h/2)||!s->actionDisabledTicks[1])return 0;
   }else if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)return 0;
   if(!dm1prisoner_all_live(s)||!dm1wt_retreat(s))return 0;
  }
  if(!dm1wt_poison(s)||!dm1prisoner_all_live(s))return 0;
  int after=g->health[0]?g->count+1:0;
  if(after!=2||before!=2)return 0;
  int observedX=-1,observedY=-1;unsigned observedCells=0;
  int observedMap=locate_group(s,gi,&observedX,&observedY,&observedCells);
  fprintf(stderr,"PRISONER BLOCKER actual C04%d turn%d count%d->%d allFourLive1 party%d,%d HP%u/%u/%u targetMap%d xy%d,%d behavior%d targetHP%u/%u/%u/%u T%u\n",gi,turn,before,after,s->world.party.mapX,s->world.party.mapY,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,observedMap,observedX,observedY,g->behavior,g->health[0],g->health[1],g->health[2],g->health[3],s->world.gameTick);
 }
 return 0; /* The unchanged 512-decision budget never asserts passage. */
}

static int dm1prisoner_contact(M11_GameViewState *s,unsigned char *fb)
{
 if(!pose(s,3,0,3,2))return 0;
 if(dm1m3_group(s,0,4)<0&&!dm1p_walk(s,fb,0,4,2))return 0;
 /* The destroyed-door square has a wall to its east. Take the next real
  * empty floor before waiting for contact; do not install a target or scent. */
 if(dm1m3_group(s,0,5)<0&&(!dm1cavern_wait_step_gate(s)||
    !dm1p_walk(s,fb,0,5,2)||!dm1wt_poison(s)))return 0;
 /* A second currently empty corridor floor permits a genuine adjacent
  * sight contact. Keep the original ATTACK/APPROACH predicate unchanged. */
 /* An empty goal beyond an occupied neck is not a reachable contact
  * floor. Keep the actual adjacent sight pose instead of walking through
  * the living Worm on 0,5. The planner is read-only. */
 if(dm1m3_group(s,0,6)<0&&dm1m3_walk_one(s,0,6,1,0)&&(!dm1cavern_wait_step_gate(s)||
    !dm1p_walk(s,fb,0,6,1)||!dm1wt_poison(s)))return 0;
 fprintf(stderr,"PRISONER actual contact floor%d,%d,d%d GT%u\n",s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);
 for(int wait=0;wait<64;wait++){
  if(!dm1wt_poison(s))return 0;
  for(int gi=33;gi<=37;gi++){if(gi==35)continue;int x,y;unsigned c;
   if(locate_group(s,gi,&x,&y,&c)!=3)return 0;
   if(abs(x-s->world.party.mapX)+abs(y-s->world.party.mapY)>3)continue;
   if(s->world.things->groups[gi].behavior==DM1_BEHAVIOR_ATTACK||s->world.things->groups[gi].behavior==DM1_BEHAVIOR_APPROACH){
    dm1prisoner_lured_group=gi;fprintf(stderr,"PRISONER actual sight contact C04%d pose%d,%d behavior%d party%d,%d GT%u\n",gi,x,y,s->world.things->groups[gi].behavior,s->world.party.mapX,s->world.party.mapY,s->world.gameTick);return 1;
   }
  }
  if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)return 0;
 }
 dm1p_frontier(s,0,3,1);return 0;
}
static int dm1prisoner_lure_walk(M11_GameViewState *s,unsigned char *fb,int x,int y,int d)
{
 int leash=dm1prisoner_lured_group>=36?1:2;
 for(int step=0;step<256&&!pose(s,3,x,y,d);step++){
  if(!dm1cavern_wait_step_gate(s)||!dm1wt_poison(s))return 0;
  if(dm1m3_walk_one(s,6,6,1,0)){
   fprintf(stderr,"PRISONER actual stair corridor becomes reachable party%d,%d T%u\n",s->world.party.mapX,s->world.party.mapY,s->world.gameTick);
   if(!dm1p_walk(s,fb,6,6,1)||!dm1prisoner_all_live(s))return 0;
   return 2;
  }
  int near=64;{int gi=dm1prisoner_lured_group;int gx,gy;unsigned c;if(locate_group(s,gi,&gx,&gy,&c)==3){int v=abs(gx-s->world.party.mapX)+abs(gy-s->world.party.mapY);if(v<near)near=v;}}
  if(near>leash){int waited=0;for(;waited<64&&near>leash;waited++){
   if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||!dm1wt_poison(s))return 0;
   near=64;{int gi=dm1prisoner_lured_group;int gx,gy;unsigned c;if(locate_group(s,gi,&gx,&gy,&c)==3){int v=abs(gx-s->world.party.mapX)+abs(gy-s->world.party.mapY);if(v<near)near=v;}}
  }if(near>leash){dm1p_frontier(s,x,y,d);return 0;}}
  for(int h=0;h<3;h++)if(s->world.party.champions[h].hp.current<s->world.party.champions[h].hp.maximum/2&&s->world.things->potions[21].type==14)if(!dm1cavern_drink_ready_vi(s,fb,h))return 0;
  if(!dm1m3_walk_one(s,x,y,d,0)){dm1p_frontier(s,x,y,d);return 0;}
  if(!dm1m3_walk_one(s,x,y,d,1))return 0;
 }
 return pose(s,3,x,y,d);
}
static int dm1prisoner_east_corridor(M11_GameViewState *s,unsigned char *fb)
{
 if(!dm1wt_front_formation(s,fb))return 0;
 /* Use the genuinely prepared finite dose before exposing the injured
  * front champion to another native contact/poison phase. */
 for(int h=0;h<3;h++)if(s->world.party.champions[h].hp.current<s->world.party.champions[h].hp.maximum/2&&
    s->world.things->potions[21].type==14)
  if(!dm1cavern_drink_ready_vi(s,fb,h))return 0;
 if(s->world.lifecycle.champions[1].poisonEventCount && !dm1prisoner_prepare_antivenin(s,fb))return 0;
 if(!dm1prisoner_contact(s,fb))return 0;
 if(s->world.things->potions[21].type==10&&!dm1prisoner_drink_antivenin(s,fb,1))return 0;
 int residentLures=0;
 if(!dm1prisoner_lure_walk(s,fb,0,3,1))return 0;
 if(pose(s,3,6,6,1))return 1;
north_again: ;
 static const int north[][3]={{8,3,0},{8,2,1},{9,2,0},{9,1,1},{11,1,2},{11,4,3},{10,4,2},{10,6,3},{9,6,2},{9,8,2}};
 for(unsigned k=0;k<sizeof(north)/sizeof(north[0]);k++){
  if(!dm1prisoner_lure_walk(s,fb,north[k][0],north[k][1],north[k][2]))return 0;
  if(pose(s,3,6,6,1))return 1;
 }
 /* Use source-passable southern floors as well as the six-cell ring.
  * The planner is read-only and every accepted edge is a real command. */
 static const int tail[2][2]={{6,10},{10,8}};int target=0;
 int westernPath=0;
 for(int decision=0;decision<256;decision++){
  if(!dm1cavern_wait_step_gate(s)||!dm1wt_poison(s)||!dm1prisoner_all_live(s))return 0;
  if(dm1m3_walk_one(s,0,5,2,0)){westernPath=1;break;}
  if(s->world.party.mapX==tail[target][0]&&s->world.party.mapY==tail[target][1])target^=1;
  if(!dm1m3_walk_one(s,tail[target][0],tail[target][1],0,0))target^=1;
  uint32_t beforeDecision=s->world.gameTick;
  if(dm1m3_walk_one(s,tail[target][0],tail[target][1],0,0)){
   if(!dm1m3_walk_one(s,tail[target][0],tail[target][1],0,1))return 0;
  }
  if(s->world.gameTick==beforeDecision&&M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)return 0;
  if(decision==0||(!(decision%32)&&s->world.party.mapX==6&&s->world.party.mapY==10)){
   dm1p_frontier(s,0,5,2);
   for(int sx=0;sx<s->world.dungeon->maps[3].width;sx++)for(int sy=0;sy<s->world.dungeon->maps[3].height;sy++)if((dm1m3_square(s,sx,sy)>>5)==DUNGEON_ELEMENT_STAIRS){
    struct PartyState_Compat projected=s->world.party;struct StairsTransitionResult_Compat stairs;
    projected.mapX=sx;projected.mapY=sy;
    if(F0705_MOVEMENT_ResolveStairsTransition_Compat(s->world.dungeon,&projected,&stairs)&&stairs.transitioned)
     fprintf(stderr,"PRISONER native stairs%d,%d up%d toMap%d destination%d,%d,d%d\n",sx,sy,stairs.stairUp,stairs.toMapIndex,stairs.newMapX,stairs.newMapY,stairs.newDirection);
   }
   for(int hero=0;hero<3;hero++)for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++){
    unsigned short t=s->world.party.champions[hero].inventory[slot];
    if(t==THING_NONE||t==THING_ENDOFLIST||THING_GET_TYPE(t)!=THING_TYPE_JUNK)continue;
    int type=s->world.things->junks[THING_GET_INDEX(t)].type;
    if(type==42||type==43)fprintf(stderr,"PRISONER actual carried magic-box hero%d slot%d thing%04x junkType%d owners%d\n",hero,slot,t,type,dm1cavern_owners(s,t));
   }
  }
  fprintf(stderr,"PRISONER south-tail decision%d goal%d,%d party%d,%d HP%u/%u/%u T%u\n",decision,tail[target][0],tail[target][1],s->world.party.mapX,s->world.party.mapY,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.gameTick);
 }
 if(!westernPath){dm1p_frontier(s,0,5,2);return 0;}
 if(!dm1p_walk(s,fb,0,5,2)||!dm1p_walk(s,fb,0,6,1))return 0;
 for(int step=0;step<64&&s->world.party.mapX<6;step++){
  if(!dm1cavern_wait_step_gate(s)||!dm1wt_poison(s))return 0;
  int nx=s->world.party.mapX+1;int blocker=dm1m3_group(s,nx,6);
  if(blocker>=0){
   dm1p_frontier(s,6,6,1);
   /* The freshly observed resident remains a real source-owned chaser.
    * Repeat the actual northern/southern lure rather than move its owner. */
   if((blocker!=36&&blocker!=37)||residentLures>=4||!dm1prisoner_all_live(s))return 0;
   int contacted=0;
   for(int wait=0;wait<64&&!contacted;wait++){
    int bx,by;unsigned bc;
    if(!dm1wt_poison(s)||!dm1prisoner_all_live(s)||locate_group(s,blocker,&bx,&by,&bc)!=3)return 0;
    int behavior=s->world.things->groups[blocker].behavior;
    contacted=abs(bx-s->world.party.mapX)+abs(by-s->world.party.mapY)<=3&&
     (behavior==DM1_BEHAVIOR_ATTACK||behavior==DM1_BEHAVIOR_APPROACH);
    if(!contacted&&M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)return 0;
   }
   if(!contacted)return 0;
   dm1prisoner_lured_group=blocker;++residentLures;
   fprintf(stderr,"PRISONER fresh resident lure%d actualC04%d party%d,%d behavior%d T%u\n",residentLures,blocker,s->world.party.mapX,s->world.party.mapY,s->world.things->groups[blocker].behavior,s->world.gameTick);
   if(!dm1prisoner_lure_walk(s,fb,0,3,1))return 0;
   if(pose(s,3,6,6,1))return 1;
   goto north_again;
  }
  if(!dm1m3_walk_one(s,nx,6,1,1))return 0;
 }
 return pose(s,3,6,6,1);
}

#endif
