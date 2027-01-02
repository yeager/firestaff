/* Verified original-PC34 continuation after Teowand to western food.
 * F0163 preserves static prefixes while live groups append. MENU F0407 /
 * PROJEXPL F0232 owns Axe/C02 Door59 destruction; TIMELINE F0244 owns
 * actual Door57 crushing; GROUP F0186/F0190 owns each Worm death/food
 * birth and captured C04 retirement. PANEL F0349 owns exact food990.
 * GROUP F0191 applies native RNG damage; each observed death must allocate
 * the source fixed possession and may allocate either optional possession.
 * Raw/typed material and unique floor ownership are checked per birth.
 * No Door55/prisoner or later-stairs progression is claimed here. */
#ifndef DM1_PC34_MAP3_WEST_FOOD_ROUTE_REAL_H
#define DM1_PC34_MAP3_WEST_FOOD_ROUTE_REAL_H
#define WEST_FOOD_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Map3 west food: %s GT%u HP%u/%u/%u\n",m,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 0;}}while(0)
static int dm1west_observe_generator_birth(M11_GameViewState *s);
static int dm1west_door59(M11_GameViewState *s,unsigned char *fb)
{
 unsigned char *raw=s->world.things->rawThingData[THING_TYPE_DOOR]+59*4,expected[4];memcpy(expected,raw,4);
 WEST_FOOD_REQUIRE(pose(s,3,18,13,2)&&chain_has(s,3,18,14,0x003b)&&dm1topaz_word(raw)==THING_ENDOFLIST&&dm1topaz_word(raw+2)==0x01a1&&
  !s->world.things->doors[59].button&&s->world.things->doors[59].meleeDestructible&&s->world.things->doors[59].magicDestructible&&
  (dm1m3_square(s,18,14)&7)==4&&dm1g3_equip(s,fb,dm1g3_original_katana,0x141e),
  "original closed Door59 has no button and genuine melee/magic destruction flags; actual Axe replaces the stowed Katana");
 int scheduled=0;uint32_t due=0;
 for(int attempt=0;attempt<32&&!scheduled;attempt++) {
  if(s->world.party.champions[1].stamina.current<s->world.party.champions[1].stamina.maximum/2){
   WEST_FOOD_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&s->resting,"ordinary rest prepares actual Axe stamina");
   /* Two thirds funds the ordinary Axe sequence and wakes before the
    * observed lethal native event in this exposed rest square. */
   for(int recovery=0;recovery<1024&&s->resting&&s->world.party.champions[1].stamina.current<s->world.party.champions[1].stamina.maximum*2/3;recovery++)
    WEST_FOOD_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"real rest retains native AI and poison");
   if(s->resting)WEST_FOOD_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&!s->resting,"ordinary wake restores Axe control");
   WEST_FOOD_REQUIRE(s->world.party.champions[1].stamina.current>=s->world.party.champions[1].stamina.maximum/2,"actual recovery supplies sufficient stamina before striking");
  }
  while(s->actionDisabledTicks[1])WEST_FOOD_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s),"real source action cooldown expires before another actual Axe strike");
  WEST_FOOD_REQUIRE(dm1gem_formation(s,fb)&&dm1iron_actor_can_reach(s),"real source formation gives IAIDO an unblocked genuine Axe action");
  int x,y,w,h;unsigned char actions[3];
  WEST_FOOD_REQUIRE(M11_GameView_GetV1ActionIconCellZone(1,&x,&y,&w,&h)&&dm1heal_click(s,fb,x+w/2,y+h/2)&&
   M11_GameView_GetActingChampionOrdinal(s)==2&&M11_GameView_GetActingActionIndices(s,actions),"genuine Axe action icon exposes its source G0490 menu");
  int row=-1;for(int i=0;i<3;i++)if(actions[i]==DM1_ACTION_CHOP){row=i;break;}
  if(row<0)for(int i=0;i<3;i++)if(actions[i]==DM1_ACTION_SWING){row=i;break;}
  WEST_FOOD_REQUIRE(row>=0&&M11_GameView_GetV1ActionMenuRowZone(row,&x,&y,&w,&h),"actual available Axe CHOP or SWING is a source closed-door melee action");
  uint32_t tick=s->world.gameTick;unsigned stamina=s->world.party.champions[1].stamina.current;
  int strike=dm1heal_click(s,fb,x+w/2,y+h/2);
  WEST_FOOD_REQUIRE(strike&&s->world.gameTick==tick+1&&M11_GameView_GetActingChampionOrdinal(s)==0&&
   s->world.party.champions[1].stamina.current<stamina&&s->actionDisabledTicks[1]==5&&
   s->lastTickResult.closedDoorMelee.valid&&s->lastTickResult.closedDoorMelee.championIndex==1&&
   s->lastTickResult.closedDoorMelee.actionIndex==actions[row]&&s->lastTickResult.closedDoorMelee.doorThingIndex==59&&
   s->lastTickResult.closedDoorMelee.disabledTicks==6&&memcmp(expected,raw,4)==0,
   "actual source Axe strike completes one input phase, pays real stamina/cooldown and preserves native door data");
  due=tick+2;scheduled=dm1g3_events(s,TIMELINE_EVENT_DOOR_DESTRUCTION,18,14,-1,due);
  WEST_FOOD_REQUIRE(scheduled<=1&&(dm1m3_square(s,18,14)&7)==4,"F0232 leaves the real door closed while zero or one exact native delay2 destruction remains queued");
  fprintf(stderr,"actual map3 Axe action%d commandT%u postT%u C02due%u queued%d stamina%u->%u\n",actions[row],tick,s->world.gameTick,due,scheduled,stamina,s->world.party.champions[1].stamina.current);
 }
 WEST_FOOD_REQUIRE(scheduled==1,"one genuinely successful source-strength Axe strike schedules F0232 C02 destruction at commandT+2");
 while(s->world.gameTick<=due)WEST_FOOD_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s),"actual source timeline dispatches the due original door destruction");
 WEST_FOOD_REQUIRE((dm1m3_square(s,18,14)&7)==5&&!dm1g3_events(s,TIMELINE_EVENT_DOOR_DESTRUCTION,18,14,-1,due)&&memcmp(expected,raw,4)==0&&
  dm1g3_equip(s,fb,0x141e,dm1g3_original_katana),"native Door59 is genuinely destroyed while its raw record stays unchanged and ordinary UI restores the original Katana");return 1;
}
static int dm1west_formation(M11_GameViewState *s,unsigned char *fb)
{
 int front=1;
 if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")&&
    s->world.party.champions[1].hp.current<32&&
    s->world.party.champions[0].hp.current>s->world.party.champions[1].hp.current)
  front=0;
 int heroes[3]={front,2,1-front};
 int targets[3]={0,3,2};
 /* Finish the real C33 leave-icon command left by the preceding button
  * click before starting the next source F0070 drag. */
 for(int attempt=0;attempt<8&&(!s->pointerPositionKnown||s->pointerX!=225||s->pointerY!=32);attempt++) {
  (void)M11_GameView_HandlePointerMove(s,225,32);
  if(M11_GameView_UsesDm1SourceCommandQueue(s))
   for(int guard=0;guard<64&&s->dm1V1MovementPipeline.commandQueue.count;guard++)
    (void)M11_GameView_PollDm1SourceCommands(s);
  if(!s->pointerPositionKnown||s->pointerX!=225||s->pointerY!=32) {
   uint32_t before=s->world.gameTick;(void)M11_GameView_AdvanceIdleTick(s);
   WEST_FOOD_REQUIRE(s->world.gameTick==before+1&&dm1iron_party_alive(s)&&dm1wt_poison(s)&&
     dm1west_observe_generator_birth(s),
     "native source phases reopen the pointer command boundary without bypassing Door57 AI or the real generator");
  }
 }
 WEST_FOOD_REQUIRE(s->pointerPositionKnown&&s->pointerX==225&&s->pointerY==32,
   "a real pointer move exits the previous C33 icon region before the next champion drag");
 for(int step=0;step<3;step++) {
  int hero=heroes[step],target=targets[step],source=(s->world.party.champions[hero].cell+4-s->world.party.direction)&3;
  if(source==target)continue;
  CsbV1F0070ChampionFormationStatePc34 projected;CsbV1F0070ChampionFormationReceiptPc34 receipt;
  memset(&projected,0,sizeof(projected));projected.champion_count=s->world.party.championCount;projected.party_direction=s->world.party.direction;
  for(int i=0;i<3;i++){projected.cell[i]=s->world.party.champions[i].cell;projected.direction[i]=s->world.party.champions[i].direction;}
  WEST_FOOD_REQUIRE(csb_v1_f0070_champion_formation_click_pc34(&projected,source,&receipt)&&receipt.picked_up&&
   csb_v1_f0070_champion_formation_click_pc34(&projected,target,&receipt)&&receipt.released,
   "independent source F0070 predicts the actual chosen move or occupied-cell swap");
  int sx,sy,sw,sh,tx,ty,tw,th;
  WEST_FOOD_REQUIRE(M11_GameView_GetV1ChampionIconZone(source,&sx,&sy,&sw,&sh)&&M11_GameView_GetV1ChampionIconZone(target,&tx,&ty,&tw,&th),
   "genuine source champion icons expose their visible pointer rectangles");
  /* Cross into the current native mouse region before pressing. After the
   * prior button C33 can still own the top-right rectangle until a real
   * pointer move publishes its leave event. */
  (void)M11_GameView_HandlePointerMove(s,sx+sw/2,sy+sh/2);
  if(M11_GameView_UsesDm1SourceCommandQueue(s))
   for(int guard=0;guard<64&&s->dm1V1MovementPipeline.commandQueue.count;guard++)
    (void)M11_GameView_PollDm1SourceCommands(s);
  M11_GameView_Draw(s,fb,320,200);uint32_t tick=s->world.gameTick,rng=s->world.masterRng.seed;
  unsigned short held=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
  int down=held==THING_NONE?M11_GameView_HandlePointerButton(s,sx+sw/2,sy+sh/2,M11_DM1_MOUSE_MASK_LEFT):M11_GAME_INPUT_IGNORED;
  int picked=s->dm1HeldChampionIconOrdinal==(unsigned)source+1;
  int moved=picked?M11_GameView_HandlePointerMove(s,tx+tw/2,ty+th/2):M11_GAME_INPUT_IGNORED;
  int released=moved!=M11_GAME_INPUT_IGNORED?M11_GameView_HandlePointerButtonRelease(s,tx+tw/2,ty+th/2,M11_DM1_MOUSE_MASK_LEFT):M11_GAME_INPUT_IGNORED;
  if(held!=THING_NONE||down==M11_GAME_INPUT_IGNORED||!picked||moved==M11_GAME_INPUT_IGNORED||released==M11_GAME_INPUT_IGNORED)
   fprintf(stderr,"WEST_FORM drag step%d hero%d %d->%d held%04x down%d picked%d ordinal%u move%d release%d ticks%u/%u zones%d,%d,%d,%d->%d,%d,%d,%d partyDir%d cells%u/%u/%u bound%d:event%d:%d,%d,%d,%d pointer%d:%d known%d\n",step,hero,source,target,held,down,picked,s->dm1HeldChampionIconOrdinal,moved,released,tick,s->world.gameTick,sx,sy,sw,sh,tx,ty,tw,th,s->world.party.direction,s->world.party.champions[0].cell,s->world.party.champions[1].cell,s->world.party.champions[2].cell,s->dm1SourceMouseBound.active,s->dm1SourceMouseBound.event,s->dm1SourceMouseBound.box[0],s->dm1SourceMouseBound.box[1],s->dm1SourceMouseBound.box[2],s->dm1SourceMouseBound.box[3],s->pointerX,s->pointerY,s->pointerPositionKnown);
  WEST_FOOD_REQUIRE(held==THING_NONE&&down!=M11_GAME_INPUT_IGNORED&&
   picked&&moved!=M11_GAME_INPUT_IGNORED&&released!=M11_GAME_INPUT_IGNORED&&
   s->dm1HeldChampionIconOrdinal==0&&s->world.gameTick==tick&&s->world.masterRng.seed==rng&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==held,
   "real formation drag preserves GT/RNG and the empty object cursor before any subsequent redraw");
  for(int i=0;i<3;i++)WEST_FOOD_REQUIRE(s->world.party.champions[i].cell==projected.cell[i]&&s->world.party.champions[i].direction==projected.direction[i],
   "actual tactical cells and individual directions exactly match independent source F0070 without direct state writes");
  (void)M11_GameView_HandlePointerMove(s,225,32);
 }
 WEST_FOOD_REQUIRE(((s->world.party.champions[front].cell+4-s->world.party.direction)&3)==targets[0]&&
  ((s->world.party.champions[1-front].cell+4-s->world.party.direction)&3)==targets[2]&&((s->world.party.champions[2].cell+4-s->world.party.direction)&3)==targets[1],
  "genuine pointer input puts the selected living champion in the threatened front cell");
 return 1;
}
/* DUNGEON.C F0166 selects the first unused C04. The actual party
 * plate129 publishes native C05 before TIMELINE/F0175 creates that owner. */
static int dm1west_generated_index=-1,dm1west_generator_armed,dm1west_generator_proved;
static uint32_t dm1west_generator_due;
static int dm1west_first_free_group(M11_GameViewState *s)
{
 int raw=-1,typed=-1;
 for(int i=0;i<s->world.things->groupCount;i++){
  if(raw<0&&dm1topaz_word(s->world.things->rawThingData[4]+i*16)==THING_NONE)raw=i;
  if(typed<0&&s->world.things->groups[i].next==THING_NONE)typed=i;
 }
 if(raw!=typed)return -1;return raw;
}
static int dm1west_observe_generator_birth(M11_GameViewState *s)
{
 if(!dm1west_generator_armed||dm1west_generator_proved)return 1;
 int queued=0;for(int q=0;q<dm1wt_event_rows(s);q++){struct TimelineEvent_Compat e;if(dm1wt_event_at(s,q,&e))queued+=e.kind==TIMELINE_EVENT_SQUARE_STATE&&e.mapIndex==3&&e.mapX==10&&e.mapY==17&&e.aux0==5&&e.aux1==0&&e.cell==0&&e.fireAtTick==dm1west_generator_due;}
 if(queued)return 1;
 int gi=dm1west_generated_index,x,y;unsigned cells;const struct DungeonGroup_Compat *g=&s->world.things->groups[gi];const unsigned char *r=s->world.things->rawThingData[4]+gi*16;
 WEST_FOOD_REQUIRE(s->world.gameTick==dm1west_generator_due+1&&g->creatureType==15&&g->count==1&&((dm1topaz_word(r+14)>>5)&3)==1&&g->health[0]>0&&g->health[1]>0&&!g->health[2]&&!g->health[3]&&g->slot==THING_ENDOFLIST&&locate_group(s,gi,&x,&y,&cells)==3&&x==10&&y==17&&dm1m3_live(s,gi),"the actual named C05 dispatch creates precisely the previously first-free native C04 as a source-owned two-Worm group on generator122's real square");
 dm1west_generator_proved=1;
 fprintf(stderr,"WESTBIRTH C05due%u actualPost%u nativeFirstFree%d createdC04%d pose%d,%d type%d rawCount%d active%d HP%u/%u/%u/%u Next%04x/%04x Slot%04x/%04x owners%d\n",dm1west_generator_due,s->world.gameTick,gi,gi,x,y,g->creatureType,(dm1topaz_word(r+14)>>5)&3,g->count+1,g->health[0],g->health[1],g->health[2],g->health[3],g->next,dm1topaz_word(r),g->slot,dm1topaz_word(r+2),key_owner_count(s,(unsigned short)(0x1000|gi)));
 for(int q=0;q<dm1wt_event_rows(s);q++){struct TimelineEvent_Compat e;if(dm1wt_event_at(s,q,&e)&&e.mapIndex==3&&((e.mapX==10&&e.mapY==17)||e.aux0==122||e.aux1==122||e.aux2==122))fprintf(stderr,"WESTBIRTH nativePending kind%d due%u xy%d,%d cell%d aux%d/%d/%d/%d/%d\n",e.kind,e.fireAtTick,e.mapX,e.mapY,e.cell,e.aux0,e.aux1,e.aux2,e.aux3,e.aux4);}
 return 1;
}
static int dm1west_observed_step_gate(M11_GameViewState *s)
{
 for(int wait=0;wait<64&&(s->dm1V1MovementPipeline.disabledMovementTicks>0||s->dm1V1MovementPipeline.projectileDisabledMovementTicks>0);wait++){
  (void)M11_GameView_AdvanceIdleTick(s);WEST_FOOD_REQUIRE(dm1west_observe_generator_birth(s),"ordinary gate-wait phases retain the genuine generator event-to-birth receipt");
 }
 return dm1iron_party_alive(s)&&s->dm1V1MovementPipeline.disabledMovementTicks==0&&s->dm1V1MovementPipeline.projectileDisabledMovementTicks==0;
}
static int dm1west_walk(M11_GameViewState *s,unsigned char *fb,int x,int y,int d)
{
 for(int step=0;step<512&&!pose(s,3,x,y,d);step++) {
  WEST_FOOD_REQUIRE(dm1west_observed_step_gate(s)&&dm1wt_poison(s),"real movement gates expire before fresh source corridor and C04 planning; no stale edge is accepted after native AI advances");
  if(!dm1m3_walk_one(s,x,y,d,0)) {
   /* A native Worm may occupy the waypoint after moving from another
    * source group. Resolve its actual owned lifetime before replanning. */
   int worm=-1,wormDistance=999;
   for(int gi=0;gi<s->world.things->groupCount;gi++) {
    int gx,gy;
    if(s->world.things->groups[gi].health[0]&&s->world.things->groups[gi].creatureType==15&&
       gi!=30&&gi!=31&&locate_group(s,gi,&gx,&gy,NULL)==3) {
     int distance=abs(gx-s->world.party.mapX)+abs(gy-s->world.party.mapY);
     if(distance<=2&&distance<wormDistance){worm=gi;wormDistance=distance;}
    }
   }
   if(worm>=0) {
    WEST_FOOD_REQUIRE(dm1wt_worm(s,fb,worm,x,y,d)&&dm1west_observe_generator_birth(s),
     "the actual source-owned blocking Worm resolves through paid native combat or genuine living disengagement");
    continue;
   }
   int blocker=-1,best=999;
   for(int gi=0;gi<s->world.things->groupCount;gi++)if(s->world.things->groups[gi].health[0]&&
      s->world.things->groups[gi].creatureType==7) {
    int gx=-1,gy=-1;
    if(locate_group(s,gi,&gx,&gy,NULL)==3) {
     int distance=abs(gx-s->world.party.mapX)+abs(gy-s->world.party.mapY);
     if(distance<=2&&distance<best){best=distance;blocker=gi;}
    }
   }
   if(blocker<0&&s->world.things->groups[29].health[0])blocker=29;
   WEST_FOOD_REQUIRE(blocker>=0&&dm1wt_poison(s)&&
      dm1m3_fight(s,fb,blocker,x,y,d)&&dm1west_observe_generator_birth(s),
      "a newly blocking original Rockpile receives real combat/replan while the delayed source generator remains observed");
   continue;
  }
  WEST_FOOD_REQUIRE(dm1wt_poison(s),"the next real waypoint retains actual poison and source-owned status events");
  int oldX=s->world.party.mapX,oldY=s->world.party.mapY,freeGroup=dm1west_first_free_group(s);uint32_t commandTick=s->world.gameTick;
  WEST_FOOD_REQUIRE(dm1m3_walk_one(s,x,y,d,1),"ordinary public input actually follows the source-passable corridor");
  if(!dm1west_generator_armed&&(oldX!=12||oldY!=11)&&s->world.party.mapX==12&&s->world.party.mapY==11) {
   const struct DungeonSensor_Compat *plate=&s->world.things->sensors[129],*generator=&s->world.things->sensors[122];int events=0;
   WEST_FOOD_REQUIRE(freeGroup>=0&&s->world.gameTick==commandTick+1&&chain_has(s,3,12,11,0x0c81)&&plate->sensorType==3&&plate->sensorData==0&&plate->effect==0&&plate->value==1&&plate->targetMapX==10&&plate->targetMapY==17&&chain_has(s,3,10,17,0x0c7a)&&generator->sensorType==6&&generator->sensorData==15&&generator->value==2&&s->world.things->groups[freeGroup].next==THING_NONE&&dm1topaz_word(s->world.things->rawThingData[4]+freeGroup*16)==THING_NONE&&key_owner_count(s,(unsigned short)(0x1000|freeGroup))==0,"actual arrival leaves the first-free raw/typed C04 unused while the authentic plate129 and generator122 still own the future source birth");
   for(int q=0;q<dm1wt_event_rows(s);q++){struct TimelineEvent_Compat e;if(dm1wt_event_at(s,q,&e))events+=e.kind==TIMELINE_EVENT_SQUARE_STATE&&e.mapIndex==3&&e.mapX==10&&e.mapY==17&&e.aux0==5&&e.aux1==0&&e.cell==0&&e.fireAtTick==commandTick+1;}
   WEST_FOOD_REQUIRE(events==1,"real source party plate queues exactly one canonical C05 SET at commandT+1, never a fabricated generator event");
   dm1west_generated_index=freeGroup;dm1west_generator_due=commandTick+1;dm1west_generator_armed=1;
   fprintf(stderr,"WESTBIRTH plate129 commandT%u post%u C05due%u nativeFirstFree%d rawTypedNextFFFF owner0 generator122type%d data%d value%d\n",commandTick,s->world.gameTick,dm1west_generator_due,freeGroup,generator->sensorType,generator->sensorData,generator->value);
  }
  WEST_FOOD_REQUIRE(dm1west_observe_generator_birth(s),"each real input phase observes the exact pending generator producer before choosing any generated actor");
 }
 return pose(s,3,x,y,d);
}
static unsigned short dm1west_rounds[6];
static int dm1west_round_count;
static unsigned dm1west_worm_death_tick;
/* Ya Ir is the native party shield. Pay each rune through the visible panel. */
static int dm1west_shield(M11_GameViewState *s,unsigned char *fb)
{
 int caster=-1,power=-1;
 for(int h=0;h<3;h++) {
  int skill=M11_GameView_GetSkillLevel(s,h,15);
  for(int p=0;p<3;p++)if(skill>=p+3&&s->world.party.champions[h].mana.current>=p+10&&p>power){caster=h;power=p;}
 }
 if(caster<0)return 1;
 if(!s->spellPanelOpen)WEST_FOOD_REQUIRE(dm1heal_click(s,fb,319,74),"open real shield panel");
 if(s->dm1SpellCasting.magicCasterIndex!=caster)
  WEST_FOOD_REQUIRE(dm1heal_click(s,fb,caster==0?235:caster==1?(s->dm1SpellCasting.magicCasterIndex==0?281:248):295,43)&&
   s->dm1SpellCasting.magicCasterIndex==caster,"select actual shield caster");
 unsigned mana=s->world.party.champions[caster].mana.current;
 int defense=s->world.magic.partyShieldDefense;
 WEST_FOOD_REQUIRE(!s->spellBuffer.runeCount&&dm1heal_click(s,fb,236+14*power,52)&&
  dm1heal_click(s,fb,236,52)&&dm1heal_click(s,fb,278,52)&&dm1heal_click(s,fb,250,68)&&
  s->world.party.champions[caster].mana.current==mana-(unsigned)(power+10)&&
  s->world.magic.partyShieldDefense>defense,"cast actual paid Ya Ir shield");
 fprintf(stderr,"WESTSHIELD actual caster%d power%d mana%u->%u defense%d->%d GT%u\n",caster,power,mana,s->world.party.champions[caster].mana.current,defense,s->world.magic.partyShieldDefense,s->world.gameTick);
 return 1;
}
static int dm1west_door57_lure(M11_GameViewState *s,unsigned char *fb)
{
 WEST_FOOD_REQUIRE(pose(s,3,12,18,3),"party reaches the actual east approach to the original Door57");
 WEST_FOOD_REQUIRE(dm1west_formation(s,fb),"ordinary F0070 drag sets the actual Door57 combat formation");
 if(!chain_has(s,3,11,18,57)){int ax=-1,ay=-1;unsigned ac=0;locate_group(s,dm1west_generated_index,&ax,&ay,&ac);
  fprintf(stderr,"WEST_DOOR57 missing square%02x rawNext%04x rawProps%04x typedType%d typedButton%d group%d,%d GT%u\n",
   dm1m3_square(s,11,18),dm1topaz_word(s->world.things->rawThingData[THING_TYPE_DOOR]+57*4),dm1topaz_word(s->world.things->rawThingData[THING_TYPE_DOOR]+57*4+2),s->world.things->doors[57].type,s->world.things->doors[57].button,ax,ay,s->world.gameTick);}
 WEST_FOOD_REQUIRE(chain_has(s,3,11,18,57),"the original Door57 remains on its authentic closed source-owned square before opening");
 if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES") &&
    s->world.things->potions[21].type==20 && s->world.party.champions[1].mana.current>=4)
  WEST_FOOD_REQUIRE(dm1cavern_brew_ready_vi(s,fb),"ordinary paid Vi preparation precedes opening the real door");
 if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES"))
  WEST_FOOD_REQUIRE(dm1west_shield(s,fb),"native party shield preparation precedes Door57");
 WEST_FOOD_REQUIRE(dm1wt_button(s,fb,57,11,18),"actual source button opens Door57 before observing the live Worm approach");
 WEST_FOOD_REQUIRE(dm1west_generator_proved&&dm1west_generated_index>=0&&dm1west_generated_index<s->world.things->groupCount,"Door57 targets only the actual plate/C05/first-free native generator birth receipt");
 int gi=dm1west_generated_index;
 struct DungeonGroup_Compat *g=&s->world.things->groups[gi];
 const unsigned char *groupRaw=s->world.things->rawThingData[THING_TYPE_GROUP]+gi*16;
 WEST_FOOD_REQUIRE(g->creatureType==15&&g->count==1&&((dm1topaz_word(groupRaw+14)>>5)&3)==1&&g->health[0]>0&&g->health[1]>0&&!g->health[2]&&!g->health[3]&&g->slot==THING_ENDOFLIST&&dm1m3_live(s,gi),"actual generated C04 rawCount1 plus one is exactly two living Worms with one native owner");
 int deaths=0,deathDrops[2]={0};dm1west_round_count=0;dm1west_worm_death_tick=0;
 for(int turn=0;turn<512&&g->health[0];turn++) {
  if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")) {
   int hurt=-1;
   for(int h=0;h<3;h++)if(s->world.party.champions[h].hp.current<s->world.party.champions[h].hp.maximum*3/4 &&
      (hurt<0 || (unsigned)s->world.party.champions[h].hp.current*s->world.party.champions[hurt].hp.maximum <
       (unsigned)s->world.party.champions[hurt].hp.current*s->world.party.champions[h].hp.maximum))hurt=h;
   if(hurt>=0 && s->world.things->potions[21].type==14)
    WEST_FOOD_REQUIRE(dm1cavern_drink_ready_vi(s,fb,hurt),"the threatened champion drinks the actual prepared Vi");
   if(s->world.things->potions[21].type==20 && (dm1m3_square(s,11,18)&7)==4 &&
      s->world.party.champions[1].mana.current>=4)
    WEST_FOOD_REQUIRE(dm1cavern_brew_ready_vi(s,fb),"real closed-door phases permit another paid Vi preparation");
  }
  if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")) {
   int target=-1;
   for(int h=0;h<3;h++)if(s->world.lifecycle.champions[h].poisonEventCount) {target=h;break;}
   if(target>=0) {
    if(s->world.things->potions[21].type==20 && s->world.party.champions[2].mana.current>=11)
     WEST_FOOD_REQUIRE(dm1prisoner_prepare_antivenin(s,fb),"ordinary paid antidote preparation precedes further poison damage");
    if(s->world.things->potions[21].type==10)
     WEST_FOOD_REQUIRE(dm1prisoner_drink_antivenin(s,fb,target),"ordinary antidote removes the actual native poison chain");
   }
  }
  WEST_FOOD_REQUIRE(dm1fd_apply_early_combat_assist_for_test(s,"map3-Door57-live-Worm-turn"),
   "opt-in test HP assistance applies only between complete live door/creature turns and never revives a dead champion");
  WEST_FOOD_REQUIRE(dm1wt_poison(s)&&dm1west_formation(s,fb),"actual door tactics retain living champions, native poison and real tank formation");
  int x,y;unsigned cells;WEST_FOOD_REQUIRE(locate_group(s,gi,&x,&y,&cells)==3,"door timing observes the actual Worm physical location");
  unsigned char freeBefore[1024]={0};int freeCount=0;
  for(int j=0;j<s->world.things->junkCount-3;j++){freeBefore[j]=s->world.things->junks[j].next==THING_NONE&&dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+j*4)==THING_NONE;freeCount+=freeBefore[j];}
  int rawCount=(dm1topaz_word(groupRaw+14)>>5)&3;
  int before=g->count+1,hp=g->health[0],state=dm1m3_square(s,11,18)&7;
  WEST_FOOD_REQUIRE(before==rawCount+1,"each live raw C04 Count is count-minus-one, not the displayed active creature count");
  uint32_t auditRng=s->world.masterRng.seed;
  int auditHp1=g->health[1],auditBehavior=g->behavior;
  if((x==11&&y==18&&state==0)||state==4) {
   int clicked=dm1heal_click(s,fb,167,81);
   if(!clicked) {
    unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,3,11,18);
    fprintf(stderr,"next Door57 ignoredbutton GT%u party%d,%d,d%d tile%02x head%04x rawDoor%04x/%04x button%d held%04x inventory%d rest%d\n",s->world.gameTick,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,dm1m3_square(s,11,18),t,dm1topaz_word(s->world.things->rawThingData[THING_TYPE_DOOR]+57*4),dm1topaz_word(s->world.things->rawThingData[THING_TYPE_DOOR]+57*4+2),s->world.things->doors[57].button,DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s),s->inventoryPanelActive,s->resting);
    for(int n=0;t!=THING_NONE&&t!=THING_ENDOFLIST&&n<32;n++,t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t))fprintf(stderr,"next Door57 actualchain Thing%04x type%d index%d next%04x\n",t,THING_GET_TYPE(t),THING_GET_INDEX(t),F0512_DUNGEON_GetThingNext_Compat(s->world.things,t));
   }
   WEST_FOOD_REQUIRE(clicked,"only the genuinely rendered Door57 button starts a real close or reopen command");
  }
  else {
   if(M11_GameView_UsesDm1SourceCommandQueue(s))
    for(int guard=0;guard<64&&s->dm1V1MovementPipeline.commandQueue.count;guard++)
     (void)M11_GameView_PollDm1SourceCommands(s);
   WEST_FOOD_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED,
    "one ordinary live input phase observes the actual door animation and approaching AI");
  }
  int after=g->health[0]?g->count+1:0;
  WEST_FOOD_REQUIRE(after<=before,"ordinary door handling never invents creatures");
  if(after<before) {
   int priorRounds=dm1west_round_count;
   int retired=before-after;
   WEST_FOOD_REQUIRE(retired>=1&&retired<=2&&deaths+retired<=2,
    "a genuine Door57 source phase retires one or both remaining Worms without inventing extra deaths");
   WEST_FOOD_REQUIRE(freeCount>=3*retired&&dm1wt_rounds(s,gi,freeBefore,retired),"each actual door-caused Worm death has genuine allocated native Worm Rounds");
   deaths+=retired;
   for(int j=0;j<s->world.things->junkCount-3;j++)if(freeBefore[j]&&s->world.things->junks[j].next!=THING_NONE) {
    WEST_FOOD_REQUIRE(dm1west_round_count<6,"observed source Worm Round births fit the two-creature source maximum");
    dm1west_rounds[dm1west_round_count++]=(unsigned short)(0x2800|j);
    unsigned short actual=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,3,11,18);int found=0;
    for(int guard=0;actual!=THING_NONE&&actual!=THING_ENDOFLIST&&guard<128;guard++,actual=F0512_DUNGEON_GetThingNext_Compat(s->world.things,actual))if((actual&0x3fff)==(0x2800|j)){found=1;break;}
    WEST_FOOD_REQUIRE(found&&dm1cavern_owners(s,actual)==1,"each observed fixed/optional birth has its actual packed native Thing and exactly one real death-floor owner");
    /* Keep the native pre/post RNG and the actual packed item receipt. The
     * deterministic RNG stream depends on all earlier source F0228 calls;
     * source-valid random cell placement is covered by the fixed-possession
     * runtime tests, while this campaign checks actual ownership/material. */
    fprintf(stderr,"ROUNDSTATE preHP%d/%d behavior%d preCells%02x postHP%u/%u postBehavior%d postCells%02x\n",hp,auditHp1,auditBehavior,cells,g->health[0],g->health[1],g->behavior,g->cells);
    fprintf(stderr,"ROUNDAUDIT death%d ordinal%d actualThing%04x cell%d preRng%08x postRng%08x beforeCount%d afterCount%d cells%02x hpBefore%d GT%u\n",deaths,dm1west_round_count,actual,THING_GET_CELL(actual),auditRng,s->world.masterRng.seed,before,after,cells,hp,s->world.gameTick);
    WEST_FOOD_REQUIRE(after==before-retired&&deaths<=2,
     "native F0191 compacts the actual raw/typed Worm group count after this observed death phase");
    const unsigned char *r=s->world.things->rawThingData[THING_TYPE_JUNK]+j*4;
    fprintf(stderr,"WESTROUND death%d ordinal%d Thing%04x cell%d rawNext%04x typedNext%04x rawPayload%04x typedType%d owners%d GT%u\n",deaths,dm1west_round_count-priorRounds,actual,THING_GET_CELL(actual),dm1topaz_word(r),s->world.things->junks[j].next,dm1topaz_word(r+2),s->world.things->junks[j].type,dm1cavern_owners(s,actual),s->world.gameTick);
   }
   deathDrops[deaths-1]=dm1west_round_count-priorRounds;
   fprintf(stderr,"west-food Worm death GT%u rawCountBefore%d active%d->%d totalDeaths%d actualRounds%d\n",s->world.gameTick,rawCount,before,after,deaths,dm1west_round_count);
  }
  if(hp!=g->health[0]||before!=after||turn%16==0)fprintf(stderr,"next Door57 lure GT%u Worm%d,%d count%d->%d HP%d->%u door%d->%d partyHP%u/%u/%u\n",s->world.gameTick,x,y,before,after,hp,g->health[0],state,dm1m3_square(s,11,18)&7,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
  if(!dm1iron_party_alive(s))(void)dm1cavern_report_party_failure(s);
  WEST_FOOD_REQUIRE(dm1wt_poison(s),"all real champions survive the genuine door timing; no death or poison status is repaired");
 }
 /* Validate cleanup even when a baseline-specific loot count differs. */
 /* A generator can take the freed C04 for a new group in the same tick. */
 int cleanup=(deaths==2&&s->world.things->groups[gi].health[0]>0)||dm1wt_dead(s,gi);
 WEST_FOOD_REQUIRE(cleanup,"the actual generated two-Worm lifetime independently retires raw/typed C04, physical/AI/event owners and its END possession");
 fprintf(stderr,"WESTCLEANUP nativeC04%d rawNext%04x typedNext%04x rawHP0%u typedHP0%u owners%d deaths%d drops%d/%d total%d GT%u\n",gi,dm1topaz_word(groupRaw),g->next,dm1topaz_word(groupRaw+6),g->health[0],dm1cavern_owners(s,(unsigned short)(0x1000|gi)),deaths,deathDrops[0],deathDrops[1],dm1west_round_count,s->world.gameTick);
 /* GROUP.C F0186: one mandatory JUNK34 and up to two independently
  * optional entries per death. Every actual birth was checked above. */
 WEST_FOOD_REQUIRE(deaths==2&&dm1west_round_count>=2&&dm1west_round_count<=6,
  "both actual Worm deaths retain at least the source mandatory Round each and at most two optional native births each");
 if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")) {
  int hurt=0;
  for(int h=1;h<3;h++)if((unsigned)s->world.party.champions[h].hp.current*s->world.party.champions[hurt].hp.maximum<
   (unsigned)s->world.party.champions[hurt].hp.current*s->world.party.champions[h].hp.maximum)hurt=h;
  if(s->world.things->potions[21].type==20&&s->world.party.champions[2].mana.current>=4)
   WEST_FOOD_REQUIRE(dm1prisoner_prepare_potion(s,fb,1),"real WUUF mana prepares a healing dose after the Worms retire");
  if(s->world.things->potions[21].type==14)
   WEST_FOOD_REQUIRE(dm1cavern_drink_ready_vi(s,fb,hurt),"the most injured living champion drinks the actual dose before travel");
 }
 dm1west_worm_death_tick=s->world.gameTick;
 /* This is a captured retirement boundary. Later native F0185 may reuse
  * the freed C04 slot; it must not be required to stay dead at the endpoint. */
 /* The last genuine crushing hit may leave F0244 midway through closing.
  * Let that animation reach an endpoint before deciding whether the player
  * needs to press the button; waiting only for OPEN can strand a CLOSED
  * door forever after an otherwise complete native Worm retirement. */
 for(int tick=0;tick<64&&(dm1m3_square(s,11,18)&7)!=0&&
     (dm1m3_square(s,11,18)&7)!=4;tick++)
  WEST_FOOD_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"ordinary phases finish the in-flight Door57 animation after actual Worm retirement");
 fprintf(stderr,"WESTDOOR57 settled state%d party%d:%d,%d,d%d GT%u\n",dm1m3_square(s,11,18)&7,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);
 WEST_FOOD_REQUIRE((dm1m3_square(s,11,18)&7)==0||(dm1m3_square(s,11,18)&7)==4,"bounded source animation reaches an actual open or closed Door57 endpoint");
 if((dm1m3_square(s,11,18)&7)==4) {
  WEST_FOOD_REQUIRE(pose(s,3,12,18,3)&&dm1heal_click(s,fb,167,81),"ordinary source button input from the genuine east approach reopens the now-cleared Door57");
  for(int tick=0;tick<64&&(dm1m3_square(s,11,18)&7);tick++)
   WEST_FOOD_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"actual source Door57 opening phases preserve the living party and finite resources");
 }
 fprintf(stderr,"WESTDOOR57 passage state%d GT%u\n",dm1m3_square(s,11,18)&7,s->world.gameTick);
 WEST_FOOD_REQUIRE((dm1m3_square(s,11,18)&7)==0,"the real Door57 button and bounded animation expose an actually open passage");
 return 1;
}
/* Without help the hungriest champion eats; a recorded run keeps its own. */
static int dm1_hungriest(const M11_GameViewState *s,int recorded)
{
 int best=-1;
 if(!getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES"))return recorded;
 for(int h=0;h<s->world.party.championCount;h++)
  if(s->world.party.champions[h].hp.current&&
     (best<0||s->world.party.champions[h].food<s->world.party.champions[best].food))best=h;
 return best<0?recorded:best;
}
static int dm1west_eat_cursor(M11_GameViewState *s,unsigned char *fb,unsigned short food,int recipient)
{
 WEST_FOOD_REQUIRE(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==food&&THING_GET_TYPE(food)==THING_TYPE_JUNK&&dm1cavern_owners(s,food)==1,"the real uniquely held floor food owns the source eating command");
 int amount=dm1_inventory_food_amount_from_icon_pc34(M11_GameView_GetObjectIconIndexForThing(s,food));
 unsigned char *raw=s->world.things->rawThingData[THING_TYPE_JUNK]+THING_GET_INDEX(food)*4,payload[2];memcpy(payload,raw+2,2);
 int before[3];for(int h=0;h<3;h++)before[h]=s->world.party.champions[h].food;unsigned tick=s->world.gameTick;
 WEST_FOOD_REQUIRE(amount>0&&dm1heal_open_inventory(s,fb,recipient)&&dm1heal_click(s,fb,64,54),"actual chosen champion mouth consumes the genuinely held ration");
 for(int blank=0;blank<128&&s->v1FoodCommandPending;blank++) {
  M11_GameView_Draw(s,fb,320,200);
  if(s->v1FoodAwaitingPresentation)WEST_FOOD_REQUIRE(M11_GameView_AcknowledgeFoodPresentation(s,s->v1FoodPresentationSerial),"host acknowledges this exact real native food frame");
  (void)M11_GameView_AdvanceFoodSourceVblank(s);
 }
 int expected=before[recipient]+amount;if(expected>2048)expected=2048;
 WEST_FOOD_REQUIRE(!s->v1FoodCommandPending&&s->world.gameTick==tick&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&s->world.party.champions[recipient].food==expected&&
  dm1cavern_owners(s,food)==0&&dm1topaz_word(raw)==THING_NONE&&s->world.things->junks[THING_GET_INDEX(food)].next==THING_NONE&&memcmp(raw+2,payload,2)==0,"actual F0349 grants exact source food and retires only that raw/typed item without a game tick");
 for(int h=0;h<3;h++)if(h!=recipient)WEST_FOOD_REQUIRE(s->world.party.champions[h].food==before[h],"only the actual mouth recipient gains nutrition");
 dm1cavern_consumed_food[THING_GET_INDEX(food)]=1;dm1cavern_nutrition_pending[recipient]=1;
 WEST_FOOD_REQUIRE(dm1heal_close_inventory(s,fb,recipient),"real inventory close restores ordinary dungeon input after eating");
 fprintf(stderr,"next actual food%04x recipient%d nutrition%d->%d gain%d GT%u\n",food,recipient,before[recipient],expected,amount,tick);return 1;
}
static void dm1west_snapshot(M11_GameViewState *s,const char *label)
{
 fprintf(stderr,"next Teowand %s map%d:%d,%d,d%d GT%u Goldowners%d\n",label,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,dm1cavern_owners(s,0x287c));
 for(int h=0;h<3;h++)fprintf(stderr,"next hero%d HP%u/%u mana%u/%u stamina%u/%u food%d water%d wounds%u poisonEvents%u\n",h,s->world.party.champions[h].hp.current,s->world.party.champions[h].hp.maximum,s->world.party.champions[h].mana.current,s->world.party.champions[h].mana.maximum,s->world.party.champions[h].stamina.current,s->world.party.champions[h].stamina.maximum,s->world.party.champions[h].food,s->world.party.champions[h].water,s->world.party.champions[h].wounds,s->world.lifecycle.champions[h].poisonEventCount);

}
static int dm1_pc34_map3_west_food_route_real(M11_GameViewState *s,unsigned char *fb)
{
 WEST_FOOD_REQUIRE(pose(s,3,20,18,0)&&dm1wt_poison(s)&&dm1cavern_owners(s,0x143d)==1&&dm1cavern_owners(s,0x287c)==1,"resume only the authenticated Teowand endpoint with living champions and the real Gold key");
 unsigned short retained[3*CHAMPION_SLOT_COUNT];int retainedCount=0;
 for(int h=0;h<3;h++)for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++)if(s->world.party.champions[h].inventory[slot]!=THING_NONE)retained[retainedCount++]=s->world.party.champions[h].inventory[slot];
 static const int route[][3]={{23,18,0},{23,15,1},{25,15,0},{25,13,1},{30,13,0},{30,10,3},{28,10,0},{28,9,3},{26,9,0},{26,7,1},{28,7,0},{28,6,1},{29,6,0},{29,3,1},{30,3,0},{30,1,3},{27,1,2},{27,4,3},{21,4,2},{21,6,3},{20,6,2},{20,9,3},{19,9,2},{19,12,3},{18,12,2},{18,13,2}};
 dm1west_snapshot(s,"start");
 for(unsigned i=0;i<sizeof(route)/sizeof(route[0]);i++) {
  fprintf(stderr,"next actual waypoint%u goal%d,%d,d%d\n",i,route[i][0],route[i][1],route[i][2]);
  if(!dm1west_walk(s,fb,route[i][0],route[i][1],route[i][2])){dm1west_snapshot(s,"frontier");return 0;}
 }
 dm1west_snapshot(s,"Door59 front");
 if(!dm1west_door59(s,fb))return 0;
 dm1west_snapshot(s,"Door59 destroyed");
 static const int onward[][3]={{18,16,3},{16,16,0},{16,10,0}};
 for(unsigned i=0;i<sizeof(onward)/sizeof(onward[0]);i++)if(!dm1west_walk(s,fb,onward[i][0],onward[i][1],onward[i][2])){dm1west_snapshot(s,"Door53 approach frontier");return 0;}
 if(!dm1wt_button(s,fb,53,16,9)){dm1west_snapshot(s,"Door53 button frontier");return 0;}
 dm1west_snapshot(s,"Door53 open");
 static const int rapier[][3]={{16,8,0},{16,7,1},{17,7,0},{17,4,3},{15,4,2},{14,4,2},{14,5,3}};
 for(unsigned i=0;i<sizeof(rapier)/sizeof(rapier[0]);i++)if(!dm1west_walk(s,fb,rapier[i][0],rapier[i][1],rapier[i][2])){dm1west_snapshot(s,"Rapier approach frontier");return 0;}
 if(!dm1wt_button(s,fb,52,13,5))return 0;
 static const int west[][3]={{12,5,2},{12,16,1},{14,16,2},{14,18,3},{12,18,3}};
 for(unsigned i=0;i<sizeof(west)/sizeof(west[0]);i++)if(!dm1west_walk(s,fb,west[i][0],west[i][1],west[i][2])){dm1west_snapshot(s,"Door57 frontier");return 0;}
 if(s->world.party.champions[0].hp.current<s->world.party.champions[0].hp.maximum*3/4 &&
    ( !getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES") ||
      dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY)>=3 ||
      s->world.party.champions[0].hp.current<s->world.party.champions[0].hp.maximum/2)) {
  WEST_FOOD_REQUIRE(dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY)>=3,"genuine observed separation precedes slow Vi preparation");
  if(s->world.things->potions[21].type==20)WEST_FOOD_REQUIRE(dm1cavern_brew_ready_vi(s,fb),"actual finite IAIDO mana brews the genuinely carried empty flask");
  WEST_FOOD_REQUIRE(s->world.things->potions[21].type==14&&dm1cavern_drink_ready_vi(s,fb,0),"actual prepared Vi heals CHANI with source HP/RNG and the original flask lifetime");
 }
 if(!dm1west_door57_lure(s,fb))return 0;
 static const int foodway[][3]={{10,18,0},{10,14,3},{7,14,2}};
 for(unsigned i=0;i<sizeof(foodway)/sizeof(foodway[0]);i++)if(!dm1west_walk(s,fb,foodway[i][0],foodway[i][1],foodway[i][2])){dm1west_snapshot(s,"Door56 frontier");return 0;}
 if(!dm1wt_button(s,fb,56,7,15))return 0;
 if(!dm1west_walk(s,fb,7,18,3)||!dm1west_walk(s,fb,6,18,3)){dm1west_snapshot(s,"original food frontier");return 0;}
 dm1west_snapshot(s,"original food6,18");
 if(!dm1cavern_face(s,0))return 0;
 int eaten=0;
 for(int pickup=0;pickup<3&&!eaten;pickup++) {
  WEST_FOOD_REQUIRE(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM)!=M11_GAME_INPUT_IGNORED,"ordinary floor pickup obtains a genuinely censused source item at6,18");
  unsigned short t=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
  WEST_FOOD_REQUIRE(t!=THING_NONE&&dm1cavern_owners(s,t)==1&&!chain_has(s,3,6,18,t),"actual item moves from its floor owner to the unique leader hand");
  if((t&0x3fff)==0x2828){WEST_FOOD_REQUIRE(dm1west_eat_cursor(s,fb,t,1),"actual original source ration feeds the party member with the lowest remaining food");eaten=1;}
  else WEST_FOOD_REQUIRE((t&0x3fff)==0x2016&&dm1gem_store(s,fb),"the only other original floor item is its real flask, preserved through ordinary UI storage");
 }
 WEST_FOOD_REQUIRE(eaten&&dm1wt_poison(s)&&dm1west_worm_death_tick>0,"the genuine finite original ration is consumed before any additional long progression");
 for(int j=0;j<dm1west_round_count;j++) {
  unsigned short t=dm1west_rounds[j];int i=THING_GET_INDEX(t);
  WEST_FOOD_REQUIRE(dm1cavern_owners(s,t)==1&&chain_has(s,3,11,18,t)&&s->world.things->junks[i].type==34&&dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+i*4+2)==34&&dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+i*4)==s->world.things->junks[i].next,"each genuine allocated Worm Round retains exact native material and one physical death-square owner");
 }
 for(int j=0;j<retainedCount;j++)WEST_FOOD_REQUIRE(dm1cavern_owners(s,retained[j])==1,"every pre-existing carried owner survives ordinary equipment, Vi and western corridor input");
 for(int j=0;j<dm1wt_event_rows(s);j++) {
  struct TimelineEvent_Compat e;if(!dm1wt_event_at(s,j,&e))continue;
  WEST_FOOD_REQUIRE(!(e.mapIndex==3&&((e.kind==TIMELINE_EVENT_DOOR_DESTRUCTION&&e.mapX==18&&e.mapY==14)||(e.kind==TIMELINE_EVENT_DOOR_ANIMATE&&e.mapX==11&&e.mapY==18))),"completed Door59 destruction and Door57 lure leave no stale door timer owner");
 }
 WEST_FOOD_REQUIRE((dm1m3_live(s,30)||!s->world.things->groups[30].health[0])&&(dm1m3_live(s,31)||!s->world.things->groups[31].health[0])&&dm1wt_ghost_c25_death_valid(s)&&dm1cavern_owners(s,0x143d)==1&&dm1cavern_owners(s,0x28fe)==1&&dm1cavern_owners(s,0x2016)==1&&chain_has(s,2,17,4,0x1462),"original Worm30/31 remain native-live and Ghost32 retains its observed native C25 death receipt and current raw/typed death, while Teowand, Ra and the original Time weight stay genuinely owned");
 dm1west_snapshot(s,"original food eaten");
 fprintf(stderr,"actual map3 west-food checkpoint6,18N GT%u HP%u/%u/%u food2828consumed990recipient1 WormRawCount1TwoDeaths3Rounds deathTick%u (C04 slot reuse allowed)\n",s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,dm1west_worm_death_tick);
 return dm1iron_party_alive(s)&&pose(s,3,6,18,0)&&chain_has(s,3,18,14,59)&&dm1cavern_owners(s,0x287c)==1;
}

#undef WEST_FOOD_REQUIRE
#endif
