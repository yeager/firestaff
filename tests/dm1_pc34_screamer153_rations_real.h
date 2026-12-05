/* Verified original map1 Screamer153 ration access.
 * Include after Time and FirstGold: this late helper reuses their inventory,
 * movement and source melee oracles without early-prefix dependencies.
 * MOVESENS.C F0275/F0272 owns wall512/rotation513 and Door163;
 * MENU.C F0407 and PROJEXPL.C F0232 own actual Door21 melee/C02.
 * No pose/statistic/Thing/AI/RNG writes. */
#ifndef DM1_PC34_SCREAMER153_RATIONS_REAL_H
#define DM1_PC34_SCREAMER153_RATIONS_REAL_H
#define RATION_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Screamer153 rations: %s at %d:(%d,%d,d%d) tick%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);return 0;}}while(0)
static unsigned char *dm1ration_frame;
static int dm1ration_allow_teleporter(const M11_GameViewState *s,int map,int x,int y)
{
    /* F0267:444/484-486 leaves the corporeal party on creatures-only TP. */
    return map==1&&dm1iron_party_safe_teleporter(s,x,y);
}
static int dm1ration_scope_walk(M11_GameViewState *s,int tm,int tx,int ty,int td)
{
    for(int gate=0;gate<30&&s->dm1V1MovementPipeline.disabledMovementTicks>0;gate++) {
        if(!dm1iron_party_alive(s))return 0;
        idle(s,1);
    }
    if(s->dm1V1MovementPipeline.disabledMovementTicks>0||!dm1iron_party_alive(s))return 0;
    return dm1heal_walk_with_teleporter_policy(s,tm,tx,ty,td,dm1ration_allow_teleporter);
}
static int dm1ration_door21(M11_GameViewState *s)
{
 unsigned char *fb=dm1ration_frame;unsigned char *raw=s->world.things->rawThingData[THING_TYPE_DOOR]+21*4;
 RATION_REQUIRE(fb&&dm1iron_party_alive(s)&&dm1topaz_word(raw+2)==0x01a1&&!s->world.things->doors[21].button&&s->world.things->doors[21].meleeDestructible&&s->world.things->doors[21].magicDestructible,"actual Door21 is the original destructible buttonless trap, not an invented key gate");
 RATION_REQUIRE(dm1ration_scope_walk(s,1,28,27,1),"real ordinary steps approach the actually closed Door21 from outside its pressure trap");
 unsigned short originalWeapon=s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND];
 RATION_REQUIRE(key_owner_count(s,0x1461)==1&&chain_has(s,1,16,28,0x1461)&&s->world.things->weapons[97].type==9&&dm1ration_scope_walk(s,1,14,28,1),"ordinary collision-aware steps return to the original uniquely floor-owned Falchion near the actual fountain");
 unsigned char *alcoveDoor=s->world.things->rawThingData[THING_TYPE_DOOR]+163*4;
 RATION_REQUIRE(!s->world.things->doors[163].button&&dm1topaz_word(alcoveDoor+2)==0x0020&&(dm1gold_square(s,16,27)&7)==4&&chain_has(s,1,15,28,0xce00)&&chain_has(s,1,15,28,0xce01)&&s->world.things->sensors[512].sensorType==1&&s->world.things->sensors[512].effect==2&&s->world.things->sensors[512].value==1&&s->world.things->sensors[512].targetMapX==16&&s->world.things->sensors[512].targetMapY==27,"actual west-facing wall button512 and local rotation513 genuinely own the source buttonless alcove door");
 int wx,wy,ww,wh;M11_GameView_Draw(s,fb,320,200);uint32_t wallTick=s->world.gameTick;
 RATION_REQUIRE(M11_GameView_GetD1CWallOrnamentZone(s,&wx,&wy,&ww,&wh)&&dm1heal_click(s,fb,wx+ww/2,33+wy+wh/2)&&dm1gold_events(s,16,27,2,wallTick+1)==1,"actual rendered cell3 wall button queues its source C10TOGGLE at commandT+1 without invented access or key");
 fprintf(stderr,"153 actual Falchion wall512 clickT%u post%u Door163C10due%u\n",wallTick,s->world.gameTick,wallTick+1);
 for(int tick=0;tick<64&&(dm1gold_square(s,16,27)&7)!=0;tick++)RATION_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s),"genuine pending door animation opens the Falchion alcove through ordinary source phases");
 RATION_REQUIRE((dm1gold_square(s,16,27)&7)==0&&dm1topaz_word(alcoveDoor+2)==0x0020&&dm1topaz_word(alcoveDoor)==s->world.things->doors[163].next&&F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,1,16,27)==163&&dm1ration_scope_walk(s,1,16,28,0),"actual button-open door preserves raw/typed structural C00 and admits normal steps to the still uniquely owned original Falchion");
 RATION_REQUIRE(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM)!=M11_GAME_INPUT_IGNORED&&(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==0x1461&&!chain_has(s,1,16,28,0x1461)&&key_owner_count(s,0x1461)==1&&dm1gem_store(s,fb),"actual floor pickup and real inventory UI preserve the authentic Falchion and its unique owner");
 RATION_REQUIRE(dm1g3_equip(s,fb,originalWeapon,0x1461)&&dm1ration_scope_walk(s,1,28,27,1),"real UI equips the genuinely recovered Falchion and ordinary steps return to the actual closed trap door");
 for(int attempt=0;attempt<24&&(dm1gold_square(s,29,27)&7)!=5;attempt++) {
  while(s->actionDisabledTicks[1])RATION_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s),"native actor cooldown genuinely expires behind the closed trap door");
  int x,y,w,h;unsigned char actions[3];
  RATION_REQUIRE(M11_GameView_GetV1ActionIconCellZone(1,&x,&y,&w,&h)&&dm1heal_click(s,fb,x+w/2,y+h/2)&&M11_GameView_GetActingChampionOrdinal(s)==2&&M11_GameView_GetActingActionIndices(s,actions),"actual IAIDO Katana menu is read before choosing an allowed source door action");
  fprintf(stderr,"153 actual Door21 menu GT%u actions%d/%d/%d mana%u/%u/%u stamina%u door%02x\n",s->world.gameTick,actions[0],actions[1],actions[2],s->world.party.champions[0].mana.current,s->world.party.champions[1].mana.current,s->world.party.champions[2].mana.current,s->world.party.champions[1].stamina.current,dm1gold_square(s,29,27));
  int row=-1;for(int a=0;a<3;a++)if(actions[a]==DM1_ACTION_BASH||actions[a]==DM1_ACTION_HACK||actions[a]==DM1_ACTION_BERZERK||actions[a]==DM1_ACTION_KICK||actions[a]==DM1_ACTION_SWING||actions[a]==DM1_ACTION_CHOP){row=a;break;}
  if(row>=0) {
   uint32_t t=s->world.gameTick;int queued=0;
   RATION_REQUIRE(M11_GameView_GetV1ActionMenuRowZone(row,&x,&y,&w,&h)&&dm1heal_click(s,fb,x+w/2,y+h/2)&&s->world.gameTick==t+1&&s->lastTickResult.closedDoorMelee.valid&&s->lastTickResult.closedDoorMelee.championIndex==1&&s->lastTickResult.closedDoorMelee.doorThingIndex==21&&s->lastTickResult.closedDoorMelee.actionIndex==actions[row]&&s->lastTickResult.closedDoorMelee.disabledTicks==6&&s->actionDisabledTicks[1]==5,"real allowed melee uses its actual door receipt and exact six-tick native cooldown");
   for(int q=0;q<s->world.timeline.count;q++){const struct TimelineEvent_Compat *e=&s->world.timeline.events[q];if(e->kind==TIMELINE_EVENT_DOOR_DESTRUCTION&&e->mapIndex==1&&e->mapX==29&&e->mapY==27){RATION_REQUIRE(e->fireAtTick==t+2,"actual melee C02 remains at its source delay2 deadline");++queued;}}
   fprintf(stderr,"153 actual Door21 melee action%d T%u C02due%u count%d\n",actions[row],t,t+2,queued);
   RATION_REQUIRE(queued<=1,"one real door strike creates at most one source C02 owner");
   while(queued&&s->world.gameTick<=t+2)RATION_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s),"actual source phases dispatch the genuine delayed door destruction");
  } else {
   RATION_REQUIRE(0,"genuine equipped Falchion must actually expose a source-allowed door action before any strike");
  }
  RATION_REQUIRE(s->world.things->groups[153].health[0]>0&&s->world.things->groups[153].count==3&&key_owner_count(s,0x1099)==1,"opening the route must preserve the four original living Screamer owners until their separately proven ordinary kills");
  RATION_REQUIRE(dm1topaz_word(raw+2)==0x01a1&&dm1topaz_word(raw)==s->world.things->doors[21].next&&F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,1,29,27)==21,"actual action preserves exact Door21 property bytes, raw/typed Next and structural C00 head");
 }
 RATION_REQUIRE((dm1gold_square(s,29,27)&7)==5&&dm1iron_party_alive(s),"actual finite source actions genuinely destroy Door21 before resuming the four-Screamer hunt");
 RATION_REQUIRE(dm1g3_equip(s,fb,0x1461,originalWeapon),"ordinary UI restores the original uniquely owned Katana after the genuine Falchion door attempt");
 fprintf(stderr,"153 actual Door21 destroyed GT%u party%d,%d,d%d HP%u/%u/%u\n",s->world.gameTick,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 1;
}
static int dm1ration_blocked_approach(M11_GameViewState *s,int gx,int gy)
{
    int x,y;unsigned cells;
    if((dm1gold_square(s,29,27)&7)!=4 ||
       locate_group(s,153,&x,&y,&cells)!=1 || x!=gx || y!=gy) return -1;
    return dm1ration_door21(s);
}
/* Scoped hook/frame restore runs on both success and ordinary failure. */
static int dm1ration_resource_trip(M11_GameViewState *s,unsigned char *fb)
{
    int (*priorHook)(M11_GameViewState *,int,int)=dm1iron_blocked_approach_hook;
    unsigned char *priorFrame=dm1ration_frame;
    dm1ration_frame=fb;
    dm1iron_blocked_approach_hook=dm1ration_blocked_approach;
    int ok=dm1time_resource_trip(s,fb);
    dm1iron_blocked_approach_hook=priorHook;
    dm1ration_frame=priorFrame;
    return ok;
}
#undef RATION_REQUIRE
#endif
