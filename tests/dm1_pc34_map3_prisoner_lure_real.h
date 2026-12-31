/* Actual sight contact, bounded lure and receipt-proven Katana escape. No
 * creature pose, target, HP, RNG or timer is installed by this controller.
 * The six loop cells and northern corridors are original map3 floors. */
#ifndef DM1_PC34_MAP3_PRISONER_LURE_REAL_H
#define DM1_PC34_MAP3_PRISONER_LURE_REAL_H
#include <limits.h>
static int dm1prisoner_lured_group=-1;



/* Historical transport proof stays all-alive. After that checkpoint only
 * actual melee receipts can advance this controller-owned lifetime ledger. */
static const int dm1prisoner_residents[4]={33,34,36,37};
static struct { unsigned short hp[4];int count,deaths;unsigned short possessions[64];int possessionCount; } dm1prisoner_ledger[4];
static int dm1prisoner_ledger_active;
static int dm1prisoner_vi_prepared,dm1prisoner_vi_drunk;
static unsigned short dm1prisoner_last_round;
static int dm1prisoner_last_round_x,dm1prisoner_last_round_y;
static int dm1prisoner_pocket_vi_doses;
/* ReDMCSB CLIKMENU.C F0366 admits an open/imaginary fake wall. The
 * prisoner release opens map3 (6,5); F0702 still validates each edge. */
static int dm1prisoner_source_floor(unsigned char square)
{
 int element=square>>5;
 return element==DUNGEON_ELEMENT_CORRIDOR||element==DUNGEON_ELEMENT_DOOR||
  (element==DUNGEON_ELEMENT_FAKEWALL&&(square&5)!=0);
}
static int dm1fd_normal_katana_once(M11_GameViewState *,unsigned char *,int,int *);
static int dm1prisoner_resident_lifetimes(M11_GameViewState *s)
{
 for(int n=0;n<4;n++){
  int gi=dm1prisoner_residents[n];
  if(gi>=s->world.things->groupCount)return 0;
  const struct DungeonGroup_Compat *g=s->world.things->groups+gi;
  if(dm1prisoner_ledger_active&&dm1prisoner_ledger[n].count==0){
   if(dm1prisoner_ledger[n].deaths!=2||!dm1wt_dead(s,gi))return 0;
   continue;
  }
  if(!dm1m3_live(s,gi)||g->creatureType!=15)return 0;
  if(dm1prisoner_ledger_active){
   unsigned short expected=dm1prisoner_ledger[n].possessionCount?dm1prisoner_ledger[n].possessions[0]:THING_ENDOFLIST;
   if(g->slot!=expected)return 0;
   for(int k=0;k<dm1prisoner_ledger[n].possessionCount;k++)if(dm1cavern_owners(s,dm1prisoner_ledger[n].possessions[k])!=1)return 0;
   if(g->count+1!=dm1prisoner_ledger[n].count||
      memcmp(g->health,dm1prisoner_ledger[n].hp,sizeof(g->health)))return 0;
  }else if(g->count!=1||!g->health[0]||!g->health[1])return 0;
 }
 return 1;
}
static int dm1prisoner_begin_ledger(M11_GameViewState *s)
{
 if(dm1prisoner_ledger_active||!dm1prisoner_resident_lifetimes(s))return 0;
 memset(dm1prisoner_ledger,0,sizeof(dm1prisoner_ledger));
 for(int n=0;n<4;n++){
  const struct DungeonGroup_Compat *g=s->world.things->groups+dm1prisoner_residents[n];
  dm1prisoner_ledger[n].count=2;memcpy(dm1prisoner_ledger[n].hp,g->health,sizeof(g->health));
  unsigned short t=g->slot;
  while(t!=THING_ENDOFLIST){
   int k=dm1prisoner_ledger[n].possessionCount;
   unsigned short next;
   if(t==THING_NONE||k>=64||dm1cavern_owners(s,t)!=1||
      !dm1cavern_typed_next(s->world.things,t,&next))return 0;
   for(int j=0;j<k;j++)if((dm1prisoner_ledger[n].possessions[j]&0x3fff)==(t&0x3fff))return 0;
   dm1prisoner_ledger[n].possessions[k]=t;dm1prisoner_ledger[n].possessionCount++;t=next;
  }
 }
 dm1prisoner_ledger_active=1;return dm1prisoner_resident_lifetimes(s);
}
/* dm1p_walk() may meet one of these Worms and fight it outside the ledger;
 * dm1wt_worm() has then already checked every hit and death against native
 * receipts. Take the result over, but only as an ordinary loss: nobody joins
 * a group, nobody gains health and possessions stay with a living group. */
static int dm1prisoner_ledger_after_walk_fight(M11_GameViewState *s)
{
 if(!dm1prisoner_ledger_active)return 0;
 for(int n=0;n<4;n++){
  int gi=dm1prisoner_residents[n],now=dm1wt_dead(s,gi)?0:s->world.things->groups[gi].count+1;
  const struct DungeonGroup_Compat *g=s->world.things->groups+gi;
  if(now>dm1prisoner_ledger[n].count)return 0;
  unsigned before=0,after=0;
  for(int h=0;h<dm1prisoner_ledger[n].count;h++)before+=dm1prisoner_ledger[n].hp[h];
  for(int h=0;h<now;h++)after+=g->health[h];
  if(after>before)return 0;
  dm1prisoner_ledger[n].deaths+=dm1prisoner_ledger[n].count-now;
  dm1prisoner_ledger[n].count=now;
  if(now)memcpy(dm1prisoner_ledger[n].hp,g->health,sizeof(g->health));
 }
 return dm1prisoner_resident_lifetimes(s);
}
static int dm1prisoner_tail_events(M11_GameViewState *s,uint64_t cursor);
static void dm1prisoner_vi_initial_diagnostic(M11_GameViewState *s,const char *where)
{
 unsigned short flask=THING_NONE;int slot=-1;
 for(int i=0;i<CHAMPION_SLOT_COUNT;i++)if((s->world.party.champions[2].inventory[i]&0x3fff)==0x2015){flask=s->world.party.champions[2].inventory[i];slot=i;break;}
 unsigned short katana=s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND];
 fprintf(stderr,"PRISONER finite Vi initial %s party%d:%d,%d,d%d nearest%d prepared%d drunk%d flask%04x slot%d type%d owner%d cursor%04x Katana%04x expected%04x owner%d mana%u Healing%d cooldown%u HP%u/%u/%u poisonGuard%d lifetimeGuard%d T%u\n",
  where,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,
  dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY),dm1prisoner_vi_prepared,dm1prisoner_vi_drunk,
  flask,slot,s->world.things->potions[21].type,dm1cavern_owners(s,0x2015),
  DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s),katana,dm1g3_original_katana,
  dm1cavern_owners(s,dm1g3_original_katana),s->world.party.champions[1].mana.current,
  M11_GameView_GetSkillLevel(s,1,13),s->actionDisabledTicks[1],s->world.party.champions[0].hp.current,
  s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,
  dm1wt_poison(s),dm1prisoner_resident_lifetimes(s),s->world.gameTick);
 /* F0401 admission facts only: no menu action, RNG draw or item move. */
 for(int hero=0;hero<3;hero++){
  const struct ChampionState_Compat *champ=&s->world.party.champions[hero];
  unsigned short neck=champ->inventory[CHAMPION_SLOT_NECK];
  int neckIcon=neck==THING_NONE?-1:M11_GameView_GetObjectIconIndexForThing(s,neck);
  fprintf(stderr,"PRISONER fear actual neck hero%d fullThing%04x sourceIcon%d owners%d InfluencePermanent%lu InfluenceTemporary%d PriestPermanent%lu PriestTemporary%d modifiedInfluence%d T%u\n",
   hero,neck,neckIcon,neck==THING_NONE?0:dm1cavern_owners(s,neck),
   (unsigned long)s->world.lifecycle.champions[hero].skills20[14].experience,
   s->world.lifecycle.champions[hero].skills20[14].temporaryExperience,
   (unsigned long)s->world.lifecycle.champions[hero].skills20[2].experience,
   s->world.lifecycle.champions[hero].skills20[2].temporaryExperience,
   M11_GameView_GetSkillLevel(s,hero,14),s->world.gameTick);
  fprintf(stderr,"PRISONER fear admission hero%d Influence%d stamina%u/%u cooldown%u individualDirection%d partyDirection%d cell%d HP%u T%u\n",
   hero,M11_GameView_GetSkillLevel(s,hero,14),champ->stamina.current,champ->stamina.maximum,
   s->actionDisabledTicks[hero],champ->direction,s->world.party.direction,champ->cell,champ->hp.current,s->world.gameTick);
  for(int itemSlot=0;itemSlot<CHAMPION_SLOT_COUNT;itemSlot++){
   unsigned short thing=champ->inventory[itemSlot];
   if(thing!=THING_NONE&&M11_GameView_GetObjectIconIndexForThing(s,thing)==122)
    fprintf(stderr,"PRISONER fear actual Moonstone fullThing%04x sourceIcon122 ownerChampion%d inventorySlot%d owners%d T%u\n",
     thing,hero,itemSlot,dm1cavern_owners(s,thing),s->world.gameTick);
   if(thing!=THING_NONE&&(thing&0x3fff)==0x143d)
    fprintf(stderr,"PRISONER fear actual Teowand fullThing%04x ownerChampion%d inventorySlot%d owners%d T%u\n",
     thing,hero,itemSlot,dm1cavern_owners(s,thing),s->world.gameTick);
  }
 }
 unsigned short heldWand=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
 if(heldWand!=THING_NONE&&M11_GameView_GetObjectIconIndexForThing(s,heldWand)==122)
  fprintf(stderr,"PRISONER fear actual Moonstone fullThing%04x sourceIcon122 ownerLeaderCursor owners%d T%u\n",
   heldWand,dm1cavern_owners(s,heldWand),s->world.gameTick);
 if(heldWand!=THING_NONE&&(heldWand&0x3fff)==0x143d)
  fprintf(stderr,"PRISONER fear actual Teowand fullThing%04x ownerLeaderCursor owners%d T%u\n",heldWand,dm1cavern_owners(s,heldWand),s->world.gameTick);
 if(s->world.things->weaponCount>61&&s->world.things->weapons&&s->world.things->rawThingData[THING_TYPE_WEAPON]){
  const struct DungeonWeapon_Compat *wand=&s->world.things->weapons[61];
  const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_WEAPON]+61*4;
  unsigned payload=dm1topaz_word(raw+2);
  unsigned typedPayload=wand->type|(wand->doNotDiscard<<7)|(wand->cursed<<8)|(wand->poisoned<<9)|
   (wand->chargeCount<<10)|(wand->broken<<14)|(wand->lit<<15);
  fprintf(stderr,"PRISONER fear actual Teowand identity143d rawSubtype%u typedSubtype%u rawCharges%u typedCharges%u rawPayload%04x typedPayload%04x rawNext%04x typedNext%04x owners%d T%u\n",
   payload&127,wand->type,(payload>>10)&15,wand->chargeCount,payload,typedPayload,
   dm1topaz_word(raw),wand->next,dm1cavern_owners(s,0x143d),s->world.gameTick);
 }
 dm1p_frontier(s,3,3,1);
 /* The bounded frontier helper prints nearby groups. Preserve all current
  * map3 group poses as well, so distance is attributable to real owners. */
 for(int group=0;group<s->world.things->groupCount;group++)if(s->world.things->groups[group].health[0]){
  int x,y;unsigned cells;
  if(locate_group(s,group,&x,&y,&cells)==3){
   const struct DungeonGroup_Compat *g=&s->world.things->groups[group];
   fprintf(stderr,"PRISONER finite Vi initial actual C04%d thing%04x type%d pose%d,%d count%d HP%u/%u/%u/%u cells%02x owners%d T%u\n",
    group,(THING_TYPE_GROUP<<10)|group,g->creatureType,x,y,g->count+1,g->health[0],g->health[1],g->health[2],g->health[3],cells,
    dm1cavern_owners(s,(unsigned short)((THING_TYPE_GROUP<<10)|group)),s->world.gameTick);
  }
 }

}
/* Create separation along the already traversed original north corridor,
 * using at most four actual source edges, never a leash wait or pose seed.
 * Original (3,3)->(4,3) is corridor; walls at (3..5,4..5) prevent a
 * direct southern approach. Attempt32 observed residents33/34/36/37 at
 * (1,5)/(3,6)/(6,7)/(6,6), giving snapshot ranges5/4/6/5 at (4,3).
 * These are observed inputs to waypoint choice, not future AI guarantees. */
static int dm1prisoner_vi_checkpoint(M11_GameViewState *s)
{
 dm1prisoner_vi_initial_diagnostic(s,"before onward checkpoint edges");
 /* The first two squares can still be within three tiles of a
  * released Worm. Continue along the same eastbound corridor up to
  * the turn at (8,3), checking every real edge and its receipts. */
 int normal=getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")!=NULL;
 int lastX=8;
 if(!pose(s,3,0,3,1)||!dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s))return 0;
 for(int step=0;step<lastX;step++){
  uint64_t cursor=s->world.dm1RuntimeEventSequence;
  int gated=dm1cavern_wait_step_gate(s);
  int receipts=dm1prisoner_tail_events(s,cursor);
  if(!gated||!receipts||!dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s))return 0;
  struct PartyState_Compat predicted=s->world.party;struct MovementResult_Compat edge;
  int x=s->world.party.mapX+1;
  if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&predicted,MOVE_FORWARD,&edge)||
     edge.resultCode!=MOVE_OK||edge.newMapIndex!=3||edge.newMapX!=x||edge.newMapY!=3||
     edge.newDirection!=1||dm1m3_group(s,x,3)>=0||
     (dm1m3_square(s,x,3)>>5)!=DUNGEON_ELEMENT_CORRIDOR)return 0;
  cursor=s->world.dm1RuntimeEventSequence;uint32_t tick=s->world.gameTick;
  int moved=M11_GameView_HandleInput(s,M12_MENU_INPUT_UP);
  receipts=dm1prisoner_tail_events(s,cursor);
  fprintf(stderr,"PRISONER finite Vi actual checkpoint edge%d result%d expected%d,3,E actual%d,%d,d%d nearest%d T%u->%u\n",
   step+1,moved,x,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,
   dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY),tick,s->world.gameTick);
  if(!receipts||moved==M11_GAME_INPUT_IGNORED||s->world.gameTick!=tick+1||
     !pose(s,3,x,3,1)||!dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s))return 0;
  if(x>=(normal?2:3)&&dm1wt_nearest(s,x,3)>=4)return x;
 }
 return 0;
}
static int dm1prisoner_vi_phase(M11_GameViewState *s,int accepted,uint64_t cursor,int safeViX)
{
 int receipts=dm1prisoner_tail_events(s,cursor);
 int nearest=dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY);
 fprintf(stderr,"PRISONER finite Vi actual phase result%d nearest%d cooldown%u HP%u/%u/%u T%u\n",
  accepted,nearest,s->actionDisabledTicks[1],s->world.party.champions[0].hp.current,
  s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.gameTick);
 return accepted&&receipts&&pose(s,3,safeViX,3,1)&&nearest>=4&&
  dm1cavern_owners(s,0x2015)==1&&dm1cavern_owners(s,dm1g3_original_katana)==1&&
  dm1wt_poison(s)&&dm1prisoner_resident_lifetimes(s);
}
#define PRISONER_VI_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"PRISONER finite Vi gap: %s T%u\n",m,s->world.gameTick);return 0;}}while(0)
#define PRISONER_VI_STEP(call) (phaseCursor=s->world.dm1RuntimeEventSequence,dm1prisoner_vi_phase(s,(call),phaseCursor,safeViX))
/* Same real inventory/rune/caster/restore sequence as cavern brew_ready_vi,
 * with a safety/receipt/owner observation after each UI operation. */
static int dm1prisoner_brew_one_vi(M11_GameViewState *s,unsigned char *fb,int safeViX)
{
    uint64_t phaseCursor;
    dm1prisoner_vi_initial_diagnostic(s,"before safe Vi brew guard");
    /* The flask can still hold the dose brewed before Door58. */
    if(s->world.things->potions[21].type==14&&dm1cavern_owners(s,0x2015)==1) {
        dm1prisoner_vi_prepared=1;
        return 1;
    }
    PRISONER_VI_REQUIRE(!dm1prisoner_vi_prepared&&!dm1prisoner_vi_drunk&&pose(s,3,safeViX,3,1)&&
        dm1wt_nearest(s,safeViX,3)>=4&&dm1wt_poison(s)&&dm1prisoner_resident_lifetimes(s)&&
        s->world.things->potions[21].type==20&&dm1cavern_owners(s,0x2015)==1&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
        (s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]&0x3fff)==(dm1g3_original_katana&0x3fff)&&
        dm1cavern_owners(s,dm1g3_original_katana)==1&&s->world.party.champions[1].mana.current>=4&&M11_GameView_GetSkillLevel(s,1,13)>=2,
        "one empty original flask and actually safe post-cure checkpoint admit paid Vi");
    int flaskSlot=-1,weaponSlot=-1;unsigned short flask=THING_NONE;
    for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++) {
        unsigned short t=s->world.party.champions[2].inventory[slot];
        if(t!=THING_NONE&&THING_GET_TYPE(t)==THING_TYPE_POTION&&
            (s->world.things->potions[THING_GET_INDEX(t)].type==20||s->world.things->potions[THING_GET_INDEX(t)].type==14))
            {flask=t;flaskSlot=slot;break;}
    }
    PRISONER_VI_REQUIRE(flaskSlot>=0,"the original WUUF flask remains actually carried before preparing a dose");
    PRISONER_VI_REQUIRE((flask&0x3fff)==0x2015&&s->world.things->potions[21].type==20,"the selected carried flask is the original empty one");

    unsigned short katana=s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND];
    for(int slot=CHAMPION_SLOT_BACKPACK_1;slot<=CHAMPION_SLOT_BACKPACK_17;slot++)if(slot!=CHAMPION_SLOT_HAND_LEFT&&slot!=CHAMPION_SLOT_HAND_RIGHT&&
        s->world.party.champions[1].inventory[slot]==THING_NONE){weaponSlot=slot;break;}
    PRISONER_VI_REQUIRE(weaponSlot>=0&&PRISONER_VI_STEP(dm1heal_open_inventory(s,fb,2))&&PRISONER_VI_STEP(dm1heal_click_slot(s,fb,flaskSlot))&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==flask&&PRISONER_VI_STEP(dm1heal_open_inventory(s,fb,1))&&
        PRISONER_VI_STEP(dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND))&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==katana&&
        PRISONER_VI_STEP(dm1heal_click_slot(s,fb,weaponSlot))&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&PRISONER_VI_STEP(dm1heal_close_inventory(s,fb,1)),
        "ordinary inventory input equips the original empty flask and temporarily stows the genuine Katana");
    if(!s->spellPanelOpen)PRISONER_VI_REQUIRE(PRISONER_VI_STEP(dm1heal_click(s,fb,319,74)),"open the real rune panel for a prepared healing dose");
    if(s->dm1SpellCasting.magicCasterIndex!=1)PRISONER_VI_REQUIRE(PRISONER_VI_STEP(dm1heal_click(s,fb,s->dm1SpellCasting.magicCasterIndex==0?281:248,43))&&
        s->dm1SpellCasting.magicCasterIndex==1,"ordinary source caster tab selects actual IAIDO");
    unsigned mana=s->world.party.champions[1].mana.current;
    int healingLevel=M11_GameView_GetSkillLevel(s,1,13),power=1,viCost=3;
    static const int multiplier[6]={8,12,16,20,24,28};
    for(int candidate=1;candidate<=6;candidate++) {
        int cost=(3*multiplier[candidate-1])>>3;
        if(healingLevel>=candidate+1&&candidate+cost<=(int)mana){power=candidate;viCost=cost;}
    }
    PRISONER_VI_REQUIRE(healingLevel>=power+1&&s->spellBuffer.runeCount==0&&PRISONER_VI_STEP(dm1heal_click(s,fb,236+(power-1)*14,52))&&
        s->world.party.champions[1].mana.current==mana-power&&PRISONER_VI_STEP(dm1heal_click(s,fb,250,52))&&
        s->world.party.champions[1].mana.current==mana-power-viCost&&PRISONER_VI_STEP(dm1heal_click(s,fb,250,68))&&
        s->world.things->potions[THING_GET_INDEX(flask)].type==14&&s->spellBuffer.runeCount==0&&
        s->world.things->potions[THING_GET_INDEX(flask)].power>=power*40&&
        s->world.things->potions[THING_GET_INDEX(flask)].power<=power*40+15,
        "real Vi power is bounded by learned Healing skill and owned mana, pays exact F0399 rune costs and transforms only the original flask");
    PRISONER_VI_REQUIRE(PRISONER_VI_STEP(dm1heal_open_inventory(s,fb,1))&&PRISONER_VI_STEP(dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND))&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==flask&&PRISONER_VI_STEP(dm1heal_open_inventory(s,fb,2))&&PRISONER_VI_STEP(dm1heal_click_slot(s,fb,flaskSlot))&&
        s->world.party.champions[2].inventory[flaskSlot]==flask&&PRISONER_VI_STEP(dm1heal_open_inventory(s,fb,1))&&PRISONER_VI_STEP(dm1heal_click_slot(s,fb,weaponSlot))&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==katana&&PRISONER_VI_STEP(dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND))&&
        s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==katana&&PRISONER_VI_STEP(dm1heal_close_inventory(s,fb,1))&&
        key_owner_count(s,flask)==1&&key_owner_count(s,katana)==1,
        "actual prepared potion returns to WUUF while the original Katana and empty cursor return to ordinary combat");
    /* Carry the real prepared dose with its real casting cooldown still
     * active. Ordinary movement/action gates own subsequent elapsed time. */
    dm1prisoner_vi_prepared=1;
    fprintf(stderr,"PRISONER finite Vi prepared original%04x power%u mana%u->%u retainedCooldown%u nearest%d T%u\n",
        flask,s->world.things->potions[21].power,mana,s->world.party.champions[1].mana.current,
        s->actionDisabledTicks[1],dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY),s->world.gameTick);
    return 1;
}
#undef PRISONER_VI_STEP
#undef PRISONER_VI_REQUIRE
static int dm1prisoner_drink_finite_vi(M11_GameViewState *s,unsigned char *fb)
{
 if(!dm1prisoner_vi_prepared||dm1prisoner_vi_drunk||
    s->world.party.champions[1].hp.current*2u>=s->world.party.champions[1].hp.maximum)return 1;
 if(!s->world.party.champions[1].hp.current||s->world.things->potions[21].type!=14||
    dm1cavern_owners(s,0x2015)!=1||!dm1prisoner_resident_lifetimes(s))return 0;
 /* The existing mouth helper proves exact recipient-only HP gain,
  * original flask ownership and no additional game tick. */
 if(!dm1cavern_drink_ready_vi(s,fb,1)||s->world.things->potions[21].type!=20||
    dm1cavern_owners(s,0x2015)!=1||!dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s))return 0;
 dm1prisoner_vi_drunk=1;
 fprintf(stderr,"PRISONER finite Vi actual drink recipient1 dose1of1 HP%u cooldown%u T%u\n",
  s->world.party.champions[1].hp.current,s->actionDisabledTicks[1],s->world.gameTick);
 return 1;
}
/* One source-facing fighter and two rear casters. F0229/F0286 inspect
 * the incoming global cells; this protects only the faced side, never all
 * simultaneous directions. Every cell change is an actual F0070 drag. */
static int dm1prisoner_fighter_formation_ready(const M11_GameViewState *s)
{
 static const int targets[3]={2,1,3};
 for(int hero=0;hero<3;hero++)if(((s->world.party.champions[hero].cell+4-s->world.party.direction)&3)!=targets[hero])return 0;
 return 1;
}
static int dm1prisoner_fighter_formation(M11_GameViewState *s,unsigned char *fb)
{
 static const int targets[3]={2,1,3},order[3]={1,0,2};
 if(!dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s)||s->world.party.championCount!=3){fprintf(stderr,"PRISONER formation entry poison%d residents%d heroes%d HP%u/%u/%u T%u\n",dm1wt_poison(s),dm1prisoner_resident_lifetimes(s),s->world.party.championCount,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.gameTick);return 0;}
 for(int step=0;step<3;step++){
  int hero=order[step],target=targets[hero];
  int source=(s->world.party.champions[hero].cell+4-s->world.party.direction)&3;
  if(source==target)continue;
  CsbV1F0070ChampionFormationStatePc34 projected;CsbV1F0070ChampionFormationReceiptPc34 receipt;
  memset(&projected,0,sizeof(projected));projected.champion_count=s->world.party.championCount;projected.party_direction=s->world.party.direction;
  for(int h=0;h<3;h++){projected.cell[h]=s->world.party.champions[h].cell;projected.direction[h]=s->world.party.champions[h].direction;}
  if(!csb_v1_f0070_champion_formation_click_pc34(&projected,source,&receipt)||!receipt.picked_up||
     !csb_v1_f0070_champion_formation_click_pc34(&projected,target,&receipt)||!receipt.released){fprintf(stderr,"PRISONER formation projection fail step%d hero%d source%d target%d cells%d/%d/%d direction%d T%u\n",step,hero,source,target,projected.cell[0],projected.cell[1],projected.cell[2],projected.party_direction,s->world.gameTick);return 0;}
  int sx,sy,sw,sh,tx,ty,tw,th;
  if(!M11_GameView_GetV1ChampionIconZone(source,&sx,&sy,&sw,&sh)||
     !M11_GameView_GetV1ChampionIconZone(target,&tx,&ty,&tw,&th))return 0;
  M11_GameView_Draw(s,fb,320,200);
  uint32_t tick=s->world.gameTick,rng=s->world.masterRng.seed;uint64_t cursor=s->world.dm1RuntimeEventSequence;
  unsigned short held=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
  (void)M11_GameView_HandlePointerMove(s,sx+sw/2,sy+sh/2);
  if(M11_GameView_UsesDm1SourceCommandQueue(s))
   for(int guard=0;guard<64&&s->dm1V1MovementPipeline.commandQueue.count;guard++)
    (void)M11_GameView_PollDm1SourceCommands(s);
  M11_GameView_Draw(s,fb,320,200);
  if(held!=THING_NONE||M11_GameView_HandlePointerButton(s,sx+sw/2,sy+sh/2,M11_DM1_MOUSE_MASK_LEFT)==M11_GAME_INPUT_IGNORED||
     s->dm1HeldChampionIconOrdinal!=(unsigned)source+1||
     M11_GameView_HandlePointerMove(s,tx+tw/2,ty+th/2)==M11_GAME_INPUT_IGNORED||
     M11_GameView_HandlePointerButtonRelease(s,tx+tw/2,ty+th/2,M11_DM1_MOUSE_MASK_LEFT)==M11_GAME_INPUT_IGNORED||
     s->dm1HeldChampionIconOrdinal||s->world.gameTick!=tick||s->world.masterRng.seed!=rng||
     DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=held||!dm1prisoner_tail_events(s,cursor)||
     !dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s)){fprintf(stderr,"PRISONER formation input fail step%d hero%d source%d target%d held%04x cells%d/%d/%d expect%d/%d/%d tick%u RNG%08x\n",step,hero,source,target,held,s->world.party.champions[0].cell,s->world.party.champions[1].cell,s->world.party.champions[2].cell,projected.cell[0],projected.cell[1],projected.cell[2],s->world.gameTick,s->world.masterRng.seed);return 0;}
  for(int h=0;h<3;h++)if(s->world.party.champions[h].cell!=projected.cell[h]||
      s->world.party.champions[h].direction!=projected.direction[h])return 0;
  (void)M11_GameView_HandlePointerMove(s,225,32);
  if(s->world.gameTick!=tick||s->world.masterRng.seed!=rng)return 0;
 }
 return dm1prisoner_fighter_formation_ready(s)&&dm1wt_poison(s)&&dm1prisoner_resident_lifetimes(s);
}
/* Sum only admitted living slots after exact native lifetime validation.
 * Unused C04 HP words are historical payload, never progress credit. */
static int dm1prisoner_active_hp_pool(M11_GameViewState *s,uint64_t *pool)
{
 if(!pool)return 0;
 *pool=0;
 if(!dm1prisoner_ledger_active||!dm1prisoner_resident_lifetimes(s))return 0;
 for(int n=0;n<4;n++) {
  int count=dm1prisoner_ledger[n].count;
  if(count<0||count>4)return 0;
  for(int k=0;k<count;k++) {
   unsigned hp=dm1prisoner_ledger[n].hp[k];
   if(!hp||*pool>UINT64_MAX-hp)return 0;
   *pool+=hp;
  }
 }
 return 1;
}
static int dm1prisoner_katana_receipt(M11_GameViewState *s,unsigned char *fb,int gi,unsigned *verifiedLoss)
{
 if(!verifiedLoss)return 0;
 *verifiedLoss=0;
 int n=-1;for(int k=0;k<4;k++)if(dm1prisoner_residents[k]==gi)n=k;
 if(n<0||!dm1prisoner_ledger_active||!dm1prisoner_resident_lifetimes(s))return 0;
 int gx,gy,before=dm1prisoner_ledger[n].count;
 if(locate_group(s,gi,&gx,&gy,NULL)!=3||before<=0)return 0;
 unsigned char freeBefore[1024]={0};
 if(s->world.things->junkCount>1024)return 0;
 for(int i=0;i<s->world.things->junkCount-3;i++)freeBefore[i]=
  s->world.things->junks[i].next==THING_NONE&&dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+i*4)==THING_NONE;
 unsigned short otherHealth[1024][4];unsigned char otherCount[1024],otherType[1024];
 int groupCount=s->world.things->groupCount;
 if(groupCount>1024)return 0;
 for(int group=0;group<groupCount;group++){
  memcpy(otherHealth[group],s->world.things->groups[group].health,sizeof(otherHealth[group]));
  otherCount[group]=s->world.things->groups[group].count;otherType[group]=s->world.things->groups[group].creatureType;
 }
 uint64_t cursor=s->world.dm1RuntimeEventSequence,dropped=0;
 int action=dm1fd_normal_katana_once(s,fb,gi,NULL);
 DM1RuntimeEventReceipt_Compat events[DM1_RUNTIME_EVENT_RECEIPT_CAPACITY];
 size_t count=DM1_RuntimeEventReceiptsSince_Compat(&s->world,&cursor,events,DM1_RUNTIME_EVENT_RECEIPT_CAPACITY,&dropped);
 int attacks=0,lethal=0,damageLoss=0;
 for(size_t i=0;i<count;i++)if(events[i].kind==DM1_RUNTIME_EVENT_PLAYER_ATTACK){
  if(events[i].championIndex!=1||events[i].groupIndex!=gi)return 0;
  attacks++;lethal+=events[i].hpBefore>0&&events[i].hpAfter<=0;
  if(events[i].hpBefore<events[i].hpAfter)return 0;
  damageLoss+=events[i].hpBefore-events[i].hpAfter;
 }
 if(!action||dropped||attacks!=1)return 0;
 const struct DungeonGroup_Compat *g=s->world.things->groups+gi;
 int after=g->health[0]?g->count+1:0;
 if(after>before||before-after>1||lethal!=(before-after)||s->world.things->groupCount!=groupCount)return 0;
 int beforeHP=0,afterHP=0;
 for(int k=0;k<before;k++)beforeHP+=dm1prisoner_ledger[n].hp[k];
 for(int k=0;k<after;k++)afterHP+=g->health[k];
 if(beforeHP-afterHP!=damageLoss){fprintf(stderr,"PRISONER melee HP evidence mismatch group%d total%d->%d receiptLoss%d T%u\n",gi,beforeHP,afterHP,damageLoss,s->world.gameTick);return 0;}
 for(int group=0;group<groupCount;group++)if(group!=gi&&
  (otherCount[group]!=s->world.things->groups[group].count||otherType[group]!=s->world.things->groups[group].creatureType||
   memcmp(otherHealth[group],s->world.things->groups[group].health,sizeof(otherHealth[group]))))return 0;
 if(after<before){
  if(!dm1wt_rounds(s,gi,freeBefore,1))return 0;
  dm1prisoner_ledger[n].deaths++;
  if(!after){
   if(!dm1wt_dead(s,gi))return 0;
   for(int k=0;k<dm1prisoner_ledger[n].possessionCount;k++){
    unsigned short t=dm1prisoner_ledger[n].possessions[k];
    if(dm1cavern_owners(s,t)!=1||!chain_has(s,3,gx,gy,t))return 0;
   }
   if(gi==33&&getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")){
    dm1prisoner_last_round=THING_NONE;
    dm1prisoner_last_round_x=gx;dm1prisoner_last_round_y=gy;
    for(int j=0;j<s->world.things->junkCount-3;j++)if(freeBefore[j]){
     unsigned short round=(unsigned short)(0x2800|j);
     const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_JUNK]+j*4;
     if(s->world.things->junks[j].type==34&&dm1topaz_word(raw+2)==34&&
        chain_has(s,3,gx,gy,round)&&dm1cavern_owners(s,round)==1){
      dm1prisoner_last_round=round;break;
     }
    }
    if(dm1prisoner_last_round==THING_NONE)return 0;
    fprintf(stderr,"PRISONER native final food birth Thing%04x floor%d,%d GT%u\n",
     dm1prisoner_last_round,gx,gy,s->world.gameTick);
   }
  }
 }
 dm1prisoner_ledger[n].count=after;memcpy(dm1prisoner_ledger[n].hp,g->health,sizeof(g->health));
 fprintf(stderr,"PRISONER authenticated Katana C04%d count%d->%d lethal%d cumulativeDeaths%d T%u\n",gi,before,after,lethal,dm1prisoner_ledger[n].deaths,s->world.gameTick);
 if(!dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s))return 0;
 *verifiedLoss=(unsigned)damageLoss;
 return 1;
}
/* Combat is a bounded real-input escape, not a demanded kill. Never wait
 * beside a monster for an action cooldown and never change its owner. */
static void dm1prisoner_combat_diagnostic(M11_GameViewState *s,int gi,int decision,
 int retreat,const char *reason,int result,int expectedX,int expectedY)
{
 int gx=-1,gy=-1,targetMap=locate_group(s,gi,&gx,&gy,NULL),otherNearest=64;
 int px=s->world.party.mapX,py=s->world.party.mapY;
 for(int group=0;group<s->world.things->groupCount;group++)if(group!=gi&&s->world.things->groups[group].health[0]){
  int x,y;if(locate_group(s,group,&x,&y,NULL)==3){int range=abs(x-px)+abs(y-py);if(range<otherNearest)otherNearest=range;}
 }
 fprintf(stderr,"PRISONER combat trace %s decision%d group%d target%d:%d,%d party%d:%d,%d,d%d range%d otherNearest%d retreat%d stamina%u/%u cooldown%u inputResult%d expected%d,%d fault%d moveGate%u projectileGate%u HP%u/%u/%u T%u\n",
  reason,decision,gi,targetMap,gx,gy,s->world.party.mapIndex,px,py,s->world.party.direction,
  targetMap==3?abs(gx-px)+abs(gy-py):-1,otherNearest,retreat,
  s->world.party.champions[1].stamina.current,s->world.party.champions[1].stamina.maximum,
  s->actionDisabledTicks[1],result,expectedX,expectedY,s->world.pc34NativeTimelineFault,
  s->dm1V1MovementPipeline.disabledMovementTicks,s->dm1V1MovementPipeline.projectileDisabledMovementTicks,
  s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.gameTick);
}
/* Explicit traversal assistance, outside actual payment/receipt sequences.
 * Restore only the living fighter's current stamina to its unchanged max. */
static int dm1prisoner_apply_stamina_assist_for_test(M11_GameViewState *s,int decision)
{
 static int activationLogged;
 if(!getenv("FIRESTAFF_TEST_DM1_PRISONER_STAMINA_ASSIST")||
    !dm1fd_test_resource_assists_enabled())return 1;
 if(!s||s->partyDead||s->world.partyDead||s->world.party.mapIndex!=3||
    s->world.party.championCount!=3)return 0;
 for(int h=0;h<3;h++) {
  const struct ChampionState_Compat *hero=&s->world.party.champions[h];
  if(!hero->present||!hero->hp.current||!hero->hp.maximum)return 0;
 }
 struct ChampionState_Compat *actor=&s->world.party.champions[1];
 if(!actor->stamina.maximum)return 0;
 if(!activationLogged) {
  fprintf(stderr,"PRISONER_STAMINA_ASSIST enabled actor1 currentToUnchangedMax only decision%d pose%d:%d,%d,d%d T%u\n",
   decision,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,
   s->world.party.direction,s->world.gameTick);
  activationLogged=1;
 }
 if(actor->stamina.current<actor->stamina.maximum) {
  unsigned before=actor->stamina.current;
  actor->stamina.current=actor->stamina.maximum;
  fprintf(stderr,"PRISONER_STAMINA_ASSIST actor1 decision%d stamina%u->%u unchangedMax%u HP%u/%u mana%u/%u cooldown%u T%u\n",
   decision,before,(unsigned)actor->stamina.current,(unsigned)actor->stamina.maximum,
   (unsigned)actor->hp.current,(unsigned)actor->hp.maximum,(unsigned)actor->mana.current,
   (unsigned)actor->mana.maximum,s->actionDisabledTicks[1],s->world.gameTick);
 }
 return 1;
}
/* Only the normal-resource stair handoff avoids current first-edge
 * contact. Deliberate lure waypoints retain their original leash policy. */
static int dm1prisoner_escape_one(M11_GameViewState *s,int x,int y,int d,int execute)
{
 return dm1m3_walk_one_policy(s,x,y,d,execute,
  getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")!=NULL&&x==6&&y==6&&d==1);
}
/* A native Worm can attack on the tick after a move. Use its loaded PC34
 * attack strength as a conservative contact threshold for the real fighter. */
static int dm1prisoner_unsafe_resident_contact(M11_GameViewState *s,int x,int y,
 int *threatGroup,int *threatAttack)
{
 if(!s||s->world.party.championCount<2)return 0;
 unsigned hp=s->world.party.champions[1].hp.current;
 for(int n=0;n<4;n++){
  int gi=dm1prisoner_residents[n],gx,gy;
  if(gi<0||gi>=s->world.things->groupCount||!s->world.things->groups[gi].health[0]||
     locate_group(s,gi,&gx,&gy,NULL)!=3||abs(gx-x)+abs(gy-y)!=1)continue;
  const struct CreatureBehaviorProfile_Compat *profile=
   F0890e_ORCH_GetCreatureProfileForWorld_Compat(&s->world,s->world.things->groups[gi].creatureType);
  int attack=profile?profile->baseAttack:45;
  if(hp>(unsigned)attack)continue;
  if(threatGroup)*threatGroup=gi;
  if(threatAttack)*threatAttack=attack;
  return 1;
 }
 return 0;
}
/* Check a retreat destination's currently available exit through the same
 * source movement API used for the actual move. This is only a snapshot;
 * every subsequent decision still reobserves native creature movement. */
static int dm1prisoner_safe_onward_edge(M11_GameViewState *s,int x,int y,int direction)
{
 static const int moves[4]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT};
 for(int k=0;k<4;k++){
  struct PartyState_Compat projected=s->world.party;
  struct MovementResult_Compat edge;
  projected.mapX=x;projected.mapY=y;projected.direction=direction;
  if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&projected,moves[k],&edge)||
     edge.resultCode!=MOVE_OK||edge.newMapIndex!=3)continue;
  int nx=edge.newMapX,ny=edge.newMapY;
  if(nx<0||ny<0||nx>=32||ny>=32||dm1m3_group(s,nx,ny)>=0||
     !dm1prisoner_source_floor(dm1m3_square(s,nx,ny))||
     dm1prisoner_unsafe_resident_contact(s,nx,ny,NULL,NULL))continue;
  return 1;
 }
 return 0;
}
/* Return the first real relative movement command along a current topology
 * path from the party to a free tile adjacent to one observed live target. */
static int dm1prisoner_adjacent_path(M11_GameViewState *s,int gi,M12_MenuInput *command,
 int *expectedX,int *expectedY)
{
 static const int moves[4]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT};
 static const M12_MenuInput inputs[4]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,
  M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT};
 enum { NODE_COUNT=32*32*4 };
 int parent[NODE_COUNT],first[NODE_COUNT],queue[NODE_COUNT];
 for(int i=0;i<NODE_COUNT;i++)parent[i]=-1;
 int gx,gy;if(gi<0||gi>=s->world.things->groupCount||!s->world.things->groups[gi].health[0]||
  locate_group(s,gi,&gx,&gy,NULL)!=3)return 0;
 int start=(s->world.party.mapX*32+s->world.party.mapY)*4+(s->world.party.direction&3);
 if(start<0||start>=NODE_COUNT)return 0;
 int head=0,tail=0;queue[tail++]=start;parent[start]=start;int found=-1;
 while(head<tail&&found<0){
  int node=queue[head++],xy=node/4,x=xy/32,y=xy%32,direction=node&3;
  if((x!=s->world.party.mapX||y!=s->world.party.mapY)&&abs(x-gx)+abs(y-gy)==1){found=node;break;}
  for(int k=0;k<4;k++){
   struct PartyState_Compat projected=s->world.party;projected.mapX=x;projected.mapY=y;projected.direction=direction;
   struct MovementResult_Compat edge;
   if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&projected,moves[k],&edge)||
      edge.resultCode!=MOVE_OK||edge.newMapIndex!=3)continue;
   int nx=edge.newMapX,ny=edge.newMapY,nd=edge.newDirection&3;
   if(nx<0||ny<0||nx>=32||ny>=32||dm1m3_group(s,nx,ny)>=0||
      dm1prisoner_unsafe_resident_contact(s,nx,ny,NULL,NULL))continue;
   if(!dm1prisoner_source_floor(dm1m3_square(s,nx,ny)))continue;
   int next=(nx*32+ny)*4+nd;if(parent[next]>=0)continue;
   parent[next]=node;first[next]=node==start?inputs[k]:first[node];queue[tail++]=next;
  }
 }
 if(found<0)return 0;
 int firstNode=found;while(parent[firstNode]!=start&&parent[firstNode]!=firstNode)firstNode=parent[firstNode];
 *command=(M12_MenuInput)first[found];
 struct PartyState_Compat projected=s->world.party;
 int move=-1;for(int k=0;k<4;k++)if(inputs[k]==*command){move=moves[k];break;}
 struct MovementResult_Compat edge;
 if(move<0||!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&projected,move,&edge)||edge.resultCode!=MOVE_OK||edge.newMapIndex!=3)return 0;
 *expectedX=edge.newMapX;*expectedY=edge.newMapY;(void)firstNode;return 1;
}
static int dm1prisoner_eat_final_round(M11_GameViewState *s,unsigned char *fb)
{
 unsigned short round=dm1prisoner_last_round;
 int x=dm1prisoner_last_round_x,y=dm1prisoner_last_round_y;
 if(round==THING_NONE||s->world.party.mapIndex!=3||
    abs(s->world.party.mapX-x)+abs(s->world.party.mapY-y)!=1||
    !chain_has(s,3,x,y,round)||dm1cavern_owners(s,round)!=1||
    s->world.things->junks[THING_GET_INDEX(round)].type!=34||
    dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+THING_GET_INDEX(round)*4+2)!=34||
    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=THING_NONE)return 0;
 if(dm1wt_nearest(s,x,y)<2||dm1prisoner_unsafe_resident_contact(s,x,y,NULL,NULL)){
  fprintf(stderr,"PRISONER native food pickup unsafe floor%d,%d nearest%d fighterHP%u GT%u\n",
   x,y,dm1wt_nearest(s,x,y),s->world.party.champions[1].hp.current,s->world.gameTick);
  return 0;
 }
 if(!dm1cavern_wait_step_gate(s)||!dm1wt_poison(s)||
    dm1wt_nearest(s,x,y)<2||dm1prisoner_unsafe_resident_contact(s,x,y,NULL,NULL))return 0;
 static const int moves[4]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT};
 static const M12_MenuInput inputs[4]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT};
 int selected=-1;struct MovementResult_Compat edge;
 for(int k=0;k<4;k++){
  struct PartyState_Compat projected=s->world.party;struct MovementResult_Compat candidate;
  if(F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&projected,moves[k],&candidate)&&
     candidate.resultCode==MOVE_OK&&candidate.newMapIndex==3&&
     candidate.newMapX==x&&candidate.newMapY==y){selected=k;edge=candidate;break;}
 }
 if(selected<0||M11_GameView_HandleInput(s,inputs[selected])==M11_GAME_INPUT_IGNORED||
    s->world.party.mapIndex!=edge.newMapIndex||s->world.party.mapX!=x||s->world.party.mapY!=y||
    !dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s))return 0;
 if(M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM)==M11_GAME_INPUT_IGNORED||
    (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)!=(round&0x3fff)||
    chain_has(s,3,x,y,round)||dm1cavern_owners(s,round)!=1)return 0;
 int recipient=s->world.party.champions[0].food<=s->world.party.champions[2].food?0:2;
 if(!dm1west_eat_cursor(s,fb,DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s),recipient)||
    !dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s))return 0;
 fprintf(stderr,"PRISONER native final Round eaten floor%d,%d recipient%d GT%u\n",x,y,recipient,s->world.gameTick);
 dm1prisoner_last_round=THING_NONE;
 return 1;
}
/* Emergency caster1 Vi uses the same public inventory/rune path as the
 * original checkpoint, without its pose or post-cast cooldown wait. */
static int dm1prisoner_emergency_iaido_vi(M11_GameViewState *s,unsigned char *fb,
 uint32_t due)
{
 unsigned short flask=THING_NONE,katana=s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND];
 int flaskSlot=-1,weaponSlot=-1;
 for(int i=0;i<CHAMPION_SLOT_COUNT;i++)if((s->world.party.champions[2].inventory[i]&0x3fff)==0x2015){
  flask=s->world.party.champions[2].inventory[i];flaskSlot=i;break;
 }
 for(int i=CHAMPION_SLOT_BACKPACK_1;i<=CHAMPION_SLOT_BACKPACK_17;i++)
  if(i!=CHAMPION_SLOT_HAND_LEFT&&i!=CHAMPION_SLOT_HAND_RIGHT&&
     s->world.party.champions[1].inventory[i]==THING_NONE){weaponSlot=i;break;}
 unsigned mana=s->world.party.champions[1].mana.current;
 int skill=M11_GameView_GetSkillLevel(s,1,13);
 if(flaskSlot<0||weaponSlot<0||skill<2||mana<4||
    s->world.things->potions[21].type!=20||dm1cavern_owners(s,flask)!=1||
    dm1cavern_owners(s,katana)!=1||
    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=THING_NONE||
    due<=s->world.gameTick+1)return 0;
 uint32_t tick=s->world.gameTick;
 uint64_t cursor=s->world.dm1RuntimeEventSequence;
 if(!dm1heal_open_inventory(s,fb,2)||!dm1heal_click_slot(s,fb,flaskSlot)||
    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=flask||
    !dm1heal_open_inventory(s,fb,1)||!dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND)||
    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=katana||
    !dm1heal_click_slot(s,fb,weaponSlot)||
    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=THING_NONE||
    !dm1heal_close_inventory(s,fb,1))return 0;
 if(!s->spellPanelOpen&&!dm1heal_click(s,fb,319,74))return 0;
 if(s->dm1SpellCasting.magicCasterIndex!=1&&
    (!dm1heal_click(s,fb,s->dm1SpellCasting.magicCasterIndex==0?281:248,43)||
     s->dm1SpellCasting.magicCasterIndex!=1))return 0;
 int power=1,cost=3;static const int multiplier[6]={8,12,16,20,24,28};
 for(int p=1;p<=6;p++){
  int candidate=(3*multiplier[p-1])>>3;
  if(skill>=p+1&&p+candidate<=(int)mana){power=p;cost=candidate;}
 }
 if(s->spellBuffer.runeCount||!dm1heal_click(s,fb,236+(power-1)*14,52)||
    s->world.party.champions[1].mana.current!=mana-power||
    !dm1heal_click(s,fb,250,52)||
    s->world.party.champions[1].mana.current!=mana-power-cost||
    !dm1heal_click(s,fb,250,68)||
    s->world.things->potions[21].type!=14||s->spellBuffer.runeCount||
    s->world.things->potions[21].power<power*40||
    s->world.things->potions[21].power>power*40+15||
    s->world.gameTick>=due||!dm1prisoner_tail_events(s,cursor)||
    !dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s))return 0;
 if(!dm1heal_open_inventory(s,fb,1)||!dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND)||
    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=flask||
    !dm1heal_open_inventory(s,fb,2)||!dm1heal_click_slot(s,fb,flaskSlot)||
    s->world.party.champions[2].inventory[flaskSlot]!=flask||
    !dm1heal_open_inventory(s,fb,1)||!dm1heal_click_slot(s,fb,weaponSlot)||
    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=katana||
    !dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND)||
    s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]!=katana||
    !dm1heal_close_inventory(s,fb,1)||
    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=THING_NONE||
    dm1cavern_owners(s,flask)!=1||dm1cavern_owners(s,katana)!=1)return 0;
 fprintf(stderr,"PRISONER emergency IAIDO Vi caster1 mana%u->%u power%d flask%04x cooldown%u due%u T%u->%u\n",
  mana,s->world.party.champions[1].mana.current,power,flask,
  s->actionDisabledTicks[1],due,tick,s->world.gameTick);
 return 1;
}
/* MENU.C G0487 row16: Ya restores stamina through a real flask.
 * IAIDO temporarily equips WUUF’s flask and restores the original owners. */
static int dm1prisoner_emergency_iaido_stamina(M11_GameViewState *s,unsigned char *fb,
 uint32_t due)
{
 unsigned short flask=THING_NONE,katana=s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND];
 int flaskSlot=-1,weaponSlot=-1;
 for(int i=0;i<CHAMPION_SLOT_COUNT;i++)if((s->world.party.champions[2].inventory[i]&0x3fff)==0x2015){
  flask=s->world.party.champions[2].inventory[i];flaskSlot=i;break;
 }
 for(int i=CHAMPION_SLOT_BACKPACK_1;i<=CHAMPION_SLOT_BACKPACK_17;i++)
  if(i!=CHAMPION_SLOT_HAND_LEFT&&i!=CHAMPION_SLOT_HAND_RIGHT&&
     s->world.party.champions[1].inventory[i]==THING_NONE){weaponSlot=i;break;}
 unsigned mana=s->world.party.champions[1].mana.current;
 int skill=M11_GameView_GetSkillLevel(s,1,13);
 if(flaskSlot<0||weaponSlot<0||skill<2||mana<3||
    s->world.things->potions[21].type!=20||dm1cavern_owners(s,flask)!=1||
    dm1cavern_owners(s,katana)!=1||
    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=THING_NONE||
    due<=s->world.gameTick+1)return 0;
 uint32_t tick=s->world.gameTick;
 uint64_t cursor=s->world.dm1RuntimeEventSequence;
 if(!dm1heal_open_inventory(s,fb,2)||!dm1heal_click_slot(s,fb,flaskSlot)||
    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=flask||
    !dm1heal_open_inventory(s,fb,1)||!dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND)||
    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=katana||
    !dm1heal_click_slot(s,fb,weaponSlot)||
    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=THING_NONE||
    !dm1heal_close_inventory(s,fb,1))return 0;
 if(!s->spellPanelOpen&&!dm1heal_click(s,fb,319,74))return 0;
 if(s->dm1SpellCasting.magicCasterIndex!=1&&
    (!dm1heal_click(s,fb,s->dm1SpellCasting.magicCasterIndex==0?281:248,43)||
     s->dm1SpellCasting.magicCasterIndex!=1))return 0;
 int power=1,cost=2; /* Lo(1) + Ya(2*8/8). */
 if(mana<3||skill<2)return 0;
 if(s->spellBuffer.runeCount||!dm1heal_click(s,fb,236+(power-1)*14,52)||
    s->world.party.champions[1].mana.current!=mana-power||
    !dm1heal_click(s,fb,236,52)||
    s->world.party.champions[1].mana.current!=mana-power-cost||
    !dm1heal_click(s,fb,250,68)||
    s->world.things->potions[21].type!=11||s->spellBuffer.runeCount||
    s->world.things->potions[21].power<power*40||
    s->world.things->potions[21].power>power*40+15||
    s->world.gameTick>=due||!dm1prisoner_tail_events(s,cursor)||
    !dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s))return 0;
 if(!dm1heal_open_inventory(s,fb,1)||!dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND)||
    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=flask||
    !dm1heal_open_inventory(s,fb,2)||!dm1heal_click_slot(s,fb,flaskSlot)||
    s->world.party.champions[2].inventory[flaskSlot]!=flask||
    !dm1heal_open_inventory(s,fb,1)||!dm1heal_click_slot(s,fb,weaponSlot)||
    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=katana||
    !dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND)||
    s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]!=katana||
    !dm1heal_close_inventory(s,fb,1)||
    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=THING_NONE||
    dm1cavern_owners(s,flask)!=1||dm1cavern_owners(s,katana)!=1)return 0;
 fprintf(stderr,"PRISONER IAIDO Ya stamina caster1 mana%u->%u power%d flask%04x cooldown%u due%u T%u->%u\n",
  mana,s->world.party.champions[1].mana.current,power,flask,
  s->actionDisabledTicks[1],due,tick,s->world.gameTick);
 return 1;
}
static int dm1prisoner_clear_blocker(M11_GameViewState *s,unsigned char *fb,int gi,
 int goalX,int goalY,int goalDirection)
{
 int decision=-1,retreat=0;
#define PRISONER_COMBAT_FAIL(reason) do {dm1prisoner_combat_diagnostic(s,gi,decision,retreat,reason,-1,-1,-1);return 0;}while(0)
 int admitted=0;for(int n=0;n<4;n++)admitted|=gi==dm1prisoner_residents[n];
 if(!admitted||!dm1prisoner_ledger_active||!dm1prisoner_resident_lifetimes(s))PRISONER_COMBAT_FAIL("admission/ledger");
 uint64_t initialPool=0,acceptedDamage=0;
 if(!dm1prisoner_active_hp_pool(s,&initialPool)||initialPool>UINT64_MAX/256-1)
  PRISONER_COMBAT_FAIL("checked original active HP admission pool");
 uint64_t totalBound=256*(initialPool+1);
 if(totalBound>(uint64_t)INT_MAX)PRISONER_COMBAT_FAIL("checked finite decision counter range");
 unsigned noProgress=0;
 uint64_t recoveryTicks=0; /* Explicit real ticks, separate from controller decisions. */
 int safeViDoses=0; /* Finite source-paid WUUF casts during observed separation. */
 int pocketEscapePending=0;
 int unselectedCooldownEscapes=0;
 int lastEscapeX=-1,lastEscapeY=-1,lastEscapeGroup=-1;
 int lastEscapeAttackerX=-1,lastEscapeAttackerY=-1;
 fprintf(stderr,"PRISONER combat progress admission activeHP%llu noDamageLimit256 totalBound%llu T%u\n",
  (unsigned long long)initialPool,(unsigned long long)totalBound,s->world.gameTick);
 unsigned char visits[32][32]={{0}};
 int preparedX=-1,preparedY=-1;
 for(decision=0;(uint64_t)decision<totalBound;decision++){
  if(noProgress>=256)PRISONER_COMBAT_FAIL("256 consecutive decisions without certified positive damage");
  ++noProgress; /* Every decision counts, including every idle and miss. */
  if(getenv("FIRESTAFF_TEST_DM1_EARLY_COMBAT_ASSIST")&&
     !dm1fd_apply_early_combat_assist_for_test(s,"prisoner-resident-combat"))
   PRISONER_COMBAT_FAIL("explicit test-only living-party HP admission before an actual combat decision");
  if(!dm1prisoner_apply_stamina_assist_for_test(s,decision))
   PRISONER_COMBAT_FAIL("explicit living-party prisoner stamina assist admission");
  uint64_t currentPool=0;
  if(!dm1wt_poison(s)||!dm1prisoner_active_hp_pool(s,&currentPool)||
     acceptedDamage>initialPool||currentPool!=initialPool-acceptedDamage)
   PRISONER_COMBAT_FAIL("iteration resources/monotonic original HP ledger");
  fprintf(stderr,"PRISONER combat progress decision%d nonprogress%u acceptedDamage%llu remainingHP%llu initialHP%llu totalBound%llu T%u\n",
   decision,noProgress,(unsigned long long)acceptedDamage,(unsigned long long)currentPool,
   (unsigned long long)initialPool,(unsigned long long)totalBound,s->world.gameTick);
  int waypointOpen=dm1prisoner_escape_one(s,goalX,goalY,goalDirection,0);
  int stairOpen=dm1prisoner_escape_one(s,6,6,1,0);
  if(waypointOpen||stairOpen){
   fprintf(stderr,"PRISONER combat actual escape available decision%d requested%d,%d,d%d path%d stairPath%d party%d,%d,d%d T%u\n",
    decision,goalX,goalY,goalDirection,waypointOpen,stairOpen,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);
   return 1; /* The caller must still execute every real onward edge. */
  }
  if(!s->world.things->groups[gi].health[0]){int dead=dm1wt_dead(s,gi);dm1prisoner_combat_diagnostic(s,gi,decision,retreat,"retired target",dead,-1,-1);return dead;}
  uint64_t gateCursor=s->world.dm1RuntimeEventSequence;
  if(!dm1cavern_wait_step_gate(s)||!dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s)){
   (void)dm1prisoner_tail_events(s,gateCursor);
   PRISONER_COMBAT_FAIL("movement gate/resources/ledger");
  }
  const struct CreatureBehaviorProfile_Compat *healingThreat=
   F0890e_ORCH_GetCreatureProfileForWorld_Compat(&s->world,s->world.things->groups[gi].creatureType);
  int threatAttack=healingThreat?healingThreat->baseAttack:45;
  int canPrepareVi=safeViDoses<4&&s->world.things->potions[21].type==20&&
     s->world.party.champions[2].mana.current>=4&&M11_GameView_GetSkillLevel(s,2,13)>=2&&
     s->world.party.champions[1].hp.current<(unsigned)(threatAttack*2);
  if(canPrepareVi&&
     dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY)>=4){
   unsigned hp=s->world.party.champions[1].hp.current;
   uint32_t tick=s->world.gameTick;
   uint64_t healCursor=s->world.dm1RuntimeEventSequence;
   if(!dm1prisoner_prepare_potion(s,fb,1)||!dm1prisoner_tail_events(s,healCursor)||
      s->world.things->potions[21].type!=14||!dm1iron_party_alive(s)||
      !dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s)||
      !dm1cavern_drink_ready_vi(s,fb,1)||!dm1wt_poison(s)||
      !dm1prisoner_resident_lifetimes(s)||
      !dm1prisoner_active_hp_pool(s,&currentPool)||currentPool!=initialPool-acceptedDamage)
    PRISONER_COMBAT_FAIL("finite separated WUUF Vi receipt/resources/ledger");
   ++safeViDoses;
   fprintf(stderr,"PRISONER combat separated paid Vi dose%d fighterHP%u->%u mana%u nearest%d T%u->%u\n",
    safeViDoses,hp,s->world.party.champions[1].hp.current,
    s->world.party.champions[2].mana.current,
    dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY),tick,s->world.gameTick);
   continue; /* Native casting time may move every resident. */
  }
  int gx,gy;if(locate_group(s,gi,&gx,&gy,NULL)!=3)PRISONER_COMBAT_FAIL("target owner/map");
  int px=s->world.party.mapX,py=s->world.party.mapY;
  int distance=abs(gx-px)+abs(gy-py);
  /* A different authentic resident can enter contact during a real gate.
   * Select that observed threat locally; the caller's lure ID is unchanged. */
  if(distance!=1){
   for(int n=0;n<4;n++){
    int candidate=dm1prisoner_residents[n],x,y;
    if(candidate==gi||!s->world.things->groups[candidate].health[0])continue;
    if(locate_group(s,candidate,&x,&y,NULL)!=3)PRISONER_COMBAT_FAIL("retarget owner/map");
    if(abs(x-px)+abs(y-py)==1){
     fprintf(stderr,"PRISONER combat actual adjacent retarget decision%d old%d at%d,%d range%d new%d at%d,%d callerSelected%d cooldown%u T%u\n",
      decision,gi,gx,gy,distance,candidate,x,y,dm1prisoner_lured_group,s->actionDisabledTicks[1],s->world.gameTick);
     gi=candidate;gx=x;gy=y;distance=1;retreat=0;break;
    }
   }
  }
  if(!(decision%16))fprintf(stderr,"PRISONER combat decision%d group%d at%d,%d range%d party%d,%d cooldown%u HP%u/%u/%u T%u\n",decision,gi,gx,gy,distance,px,py,s->actionDisabledTicks[1],s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.gameTick);
  int ready=!s->actionDisabledTicks[1];
  /* CHAMPION.C F0331:2362-2412 recovers source stamina through real
   * time/food/water; moving every decision spends the recovery again.
   * Current separation is an observation, never a promise of AI safety. */
  int recoveryNearest=dm1wt_nearest(s,px,py);
  int skipRecovery=pocketEscapePending;pocketEscapePending=0;
  if(lastEscapeGroup>=0){
   int axNow=-1,ayNow=-1;
   if(ready||lastEscapeGroup>=s->world.things->groupCount||
      !s->world.things->groups[lastEscapeGroup].health[0]||
      locate_group(s,lastEscapeGroup,&axNow,&ayNow,NULL)!=3||
      axNow!=lastEscapeAttackerX||ayNow!=lastEscapeAttackerY){
    fprintf(stderr,"PRISONER cooldown escape reverse guard cleared attacker%d cooldown%u T%u\n",
     lastEscapeGroup,s->actionDisabledTicks[1],s->world.gameTick);
    lastEscapeGroup=-1;
   }
  }
  if(!ready&&unselectedCooldownEscapes<8){
   int attacker=-1,ax=-1,ay=-1;
   for(int group=0;group<s->world.things->groupCount;group++)if(group!=gi&&
      s->world.things->groups[group].health[0]&&
      s->world.things->groups[group].creatureType==15){
    int x,y;
    if(locate_group(s,group,&x,&y,NULL)==3&&abs(x-px)+abs(y-py)==1){
     attacker=group;ax=x;ay=y;break;
    }
   }
   if(attacker>=0){
    static const int moves[4]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT};
    static const M12_MenuInput inputs[4]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,
     M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT};
    int chosen=-1,score=-1;struct MovementResult_Compat edgeChosen;
    for(int k=0;k<4;k++){
     struct PartyState_Compat projected=s->world.party;
     struct MovementResult_Compat edge;
     if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&projected,moves[k],&edge)||
        edge.resultCode!=MOVE_OK||edge.newMapIndex!=3)continue;
     int x=edge.newMapX,y=edge.newMapY;
     if(x<0||y<0||x>=32||y>=32||dm1m3_group(s,x,y)>=0||
        !dm1prisoner_source_floor(dm1m3_square(s,x,y))||
        abs(ax-x)+abs(ay-y)<=1)continue;
     int safe=1,nearest=64;
     for(int group=0;group<s->world.things->groupCount;group++)if(s->world.things->groups[group].health[0]){
      int gx2,gy2;
      if(locate_group(s,group,&gx2,&gy2,NULL)!=3)continue;
      int range=abs(gx2-x)+abs(gy2-y);
      if(range<nearest)nearest=range;
      if(range==1){
       const struct CreatureBehaviorProfile_Compat *profile=
        F0890e_ORCH_GetCreatureProfileForWorld_Compat(&s->world,
         s->world.things->groups[group].creatureType);
       if(s->world.party.champions[1].hp.current<=
          (unsigned)(profile?profile->baseAttack:45))safe=0;
      }
     }
     if(!safe)continue;
     int candidate=(abs(ax-x)+abs(ay-y))*8+nearest;
     if(candidate>score){score=candidate;chosen=k;edgeChosen=edge;}
    }
    if(chosen>=0){
     uint64_t cursor=s->world.dm1RuntimeEventSequence;
     uint32_t tick=s->world.gameTick;
     int moved=M11_GameView_HandleInput(s,inputs[chosen]);
     int receipts=dm1prisoner_tail_events(s,cursor);
     fprintf(stderr,"PRISONER cooldown unselected Worm escape%d attacker%d at%d,%d party%d,%d->%d,%d selected%d fighterHP%u cooldown%u T%u->%u\n",
      unselectedCooldownEscapes+1,attacker,ax,ay,px,py,
      edgeChosen.newMapX,edgeChosen.newMapY,gi,
      s->world.party.champions[1].hp.current,s->actionDisabledTicks[1],tick,s->world.gameTick);
     if(!receipts||moved==M11_GAME_INPUT_IGNORED||s->world.gameTick!=tick+1||
        s->world.party.mapIndex!=3||s->world.party.mapX!=edgeChosen.newMapX||
        s->world.party.mapY!=edgeChosen.newMapY||!dm1wt_poison(s)||
        !dm1prisoner_resident_lifetimes(s)||
        !dm1prisoner_active_hp_pool(s,&currentPool)||
        currentPool!=initialPool-acceptedDamage)
      PRISONER_COMBAT_FAIL("cooldown unselected Worm escape input/pose/ledger");
     lastEscapeX=px;lastEscapeY=py;lastEscapeGroup=attacker;
     lastEscapeAttackerX=ax;lastEscapeAttackerY=ay;
     ++unselectedCooldownEscapes;retreat=1;continue;
    }
   }
  }
  if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")&&!skipRecovery&&!s->resting&&
     !s->world.partyIsResting&&!s->world.lifecycle.rest.isResting&&
     s->world.party.champions[1].stamina.current<s->world.party.champions[1].stamina.maximum/8&&
     distance>=2&&recoveryNearest>=2) {
   /* GAMELOOP.C:130-138 MEDIA240 includes I34E: awake F0331 is due
    * on GameTime&63==0. This declared phase consumes one controller
    * decision, never resets noProgress, and counts every actual idle.
    * CHAMPION.C F0331:2362-2412 pays recovery from finite food/water. */
   unsigned stamina=s->world.party.champions[1].stamina.current;
   unsigned cap=64u-(s->world.gameTick&63u),elapsed=0;
   int adjacent=0,recoveryEscaped=0,recoveryHealed=0;
   fprintf(stderr,"PRISONER normal recovery phase begin decision%d nonprogress%u tickCap%u stamina%u/%u recoveryTicks%llu T%u\n",
    decision,noProgress,cap,stamina,s->world.party.champions[1].stamina.maximum,
    (unsigned long long)recoveryTicks,s->world.gameTick);
   for(;elapsed<cap;elapsed++) {
    int nearest=dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY);
    uint64_t pool=0;
    if(!dm1iron_party_alive(s)||!dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s)||
       !dm1prisoner_active_hp_pool(s,&pool)||pool!=currentPool)
     PRISONER_COMBAT_FAIL("normal cadence recovery pre-tick living/ledger");
    if(nearest<2){adjacent=1;break;}
    if(s->world.lifecycle.champions[1].poisonEventCount&&
       s->world.party.champions[1].hp.current<=6){
     uint32_t due=UINT32_MAX;int poisonEvents=0;
     for(int slot=0;slot<dm1wt_event_rows(s);slot++){
      struct TimelineEvent_Compat ev;
      if(!dm1wt_event_at(s,slot,&ev))continue;
      if(ev.kind==TIMELINE_EVENT_STATUS_TIMEOUT&&ev.aux0==DM1_EVENT_POISON_CHAMPION&&
         ev.aux2==DM1_EVENT_POISON_CHAMPION&&ev.aux4==1){
       poisonEvents++;
       if(ev.fireAtTick<due)due=ev.fireAtTick;
      }
     }
     if(poisonEvents!=s->world.lifecycle.champions[1].poisonEventCount)
      PRISONER_COMBAT_FAIL("native C75 recovery census");
     if(due>=s->world.gameTick&&due-s->world.gameTick<=cap-elapsed){
      unsigned hp=s->world.party.champions[1].hp.current;
      unsigned mana=s->world.party.champions[2].mana.current;
      int potion=s->world.things->potions[21].type;
      uint32_t tick=s->world.gameTick;
      fprintf(stderr,"PRISONER native poison recovery gate decision%d fighterHP%u due%u delta%u mana%u flaskType%d nearest%d T%u\n",
       decision,hp,due,due-tick,mana,potion,nearest,tick);
      if(potion==20&&mana>=4&&M11_GameView_GetSkillLevel(s,2,13)>=2){
       uint64_t healCursor=s->world.dm1RuntimeEventSequence;
       if(!dm1prisoner_prepare_potion(s,fb,1)||!dm1prisoner_tail_events(s,healCursor)||
          s->world.things->potions[21].type!=14||
          s->world.party.champions[2].mana.current!=mana-4)
        PRISONER_COMBAT_FAIL("paid poison recovery Vi brew/receipt");
      }
      if(s->world.things->potions[21].type==20&&
         !dm1prisoner_emergency_iaido_vi(s,fb,due))
       PRISONER_COMBAT_FAIL("paid poison recovery IAIDO Vi brew/receipt");
      if(s->world.things->potions[21].type!=14||
         !dm1cavern_drink_ready_vi(s,fb,1)||
         s->world.party.champions[1].hp.current<=hp||
         !dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s)||
         !dm1prisoner_active_hp_pool(s,&pool)||pool!=currentPool)
       PRISONER_COMBAT_FAIL("native poison due before unaffordable recovery idle");
      fprintf(stderr,"PRISONER paid poison recovery Vi fighterHP%u->%u mana%u->%u due%u T%u->%u\n",
       hp,s->world.party.champions[1].hp.current,mana,
       s->world.party.champions[2].mana.current,due,tick,s->world.gameTick);
      recoveryHealed=1;break;
     }
    }
    const struct CreatureBehaviorProfile_Compat *recoveryProfile=
     F0890e_ORCH_GetCreatureProfileForWorld_Compat(&s->world,s->world.things->groups[gi].creatureType);
    if(s->world.party.champions[1].hp.current<=(unsigned)(recoveryProfile?recoveryProfile->baseAttack:45)){
     static const int moves[4]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT};
     static const M12_MenuInput inputs[4]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,
      M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT};
     int safeCount=0,safeInput=-1,safeX=-1,safeY=-1;
     for(int k=0;k<4;k++){
      struct PartyState_Compat projected=s->world.party;
      struct MovementResult_Compat edge;
      if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&projected,moves[k],&edge)||
         edge.resultCode!=MOVE_OK||edge.newMapIndex!=3)continue;
      int x=edge.newMapX,y=edge.newMapY;
      if(x<0||y<0||x>=32||y>=32||dm1m3_group(s,x,y)>=0||
         !dm1prisoner_source_floor(dm1m3_square(s,x,y))||
         dm1prisoner_unsafe_resident_contact(s,x,y,NULL,NULL))continue;
      ++safeCount;safeInput=inputs[k];safeX=x;safeY=y;
     }
     if(safeCount<=1){
      fprintf(stderr,"PRISONER normal recovery constrained exits decision%d safe%d party%d,%d fighterHP%u nearest%d T%u\n",
       decision,safeCount,s->world.party.mapX,s->world.party.mapY,
       s->world.party.champions[1].hp.current,nearest,s->world.gameTick);
      if(!safeCount){
       uint32_t due=UINT32_MAX;int poisonEvents=0;
       for(int slot=0;slot<dm1wt_event_rows(s);slot++){
        struct TimelineEvent_Compat ev;
        if(!dm1wt_event_at(s,slot,&ev))continue;
        if(ev.kind==TIMELINE_EVENT_STATUS_TIMEOUT&&ev.aux0==DM1_EVENT_POISON_CHAMPION&&
           ev.aux2==DM1_EVENT_POISON_CHAMPION&&ev.aux4==1){
         poisonEvents++;
         if(ev.fireAtTick<due)due=ev.fireAtTick;
        }
       }
       unsigned hp=s->world.party.champions[1].hp.current;
       unsigned mana=s->world.party.champions[1].mana.current;
       if(dm1prisoner_pocket_vi_doses>=2||
          poisonEvents!=s->world.lifecycle.champions[1].poisonEventCount||
          !poisonEvents)
        PRISONER_COMBAT_FAIL("normal recovery trapped: pocket dose limit or C75 census");
       fprintf(stderr,"PRISONER pocket Vi gate doses%d C75count%d due%u HP%u mana%u flaskType%d cooldown%u T%u\n",
        dm1prisoner_pocket_vi_doses,poisonEvents,due,hp,mana,s->world.things->potions[21].type,
        s->actionDisabledTicks[1],s->world.gameTick);
       if(due<=s->world.gameTick+1)
        PRISONER_COMBAT_FAIL("normal recovery trapped: C75 due before Vi can finish");
       if(s->world.things->potions[21].type!=20||mana<4||
          M11_GameView_GetSkillLevel(s,1,13)<2||
          !dm1prisoner_emergency_iaido_vi(s,fb,due)||
          s->world.things->potions[21].type!=14||
          !dm1cavern_drink_ready_vi(s,fb,1)||
          s->world.party.champions[1].hp.current<=hp||
          !dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s)||
          !dm1prisoner_active_hp_pool(s,&pool)||pool!=currentPool)
        PRISONER_COMBAT_FAIL("normal recovery trapped: no affordable native Vi exit");
       ++dm1prisoner_pocket_vi_doses;
       fprintf(stderr,"PRISONER pocket paid IAIDO Vi dose%d HP%u->%u mana%u->%u C75due%u party%d,%d nearest%d T%u\n",
        dm1prisoner_pocket_vi_doses,hp,s->world.party.champions[1].hp.current,
        mana,s->world.party.champions[1].mana.current,due,
        s->world.party.mapX,s->world.party.mapY,
        dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY),s->world.gameTick);
       pocketEscapePending=s->world.party.champions[1].hp.current>
        (unsigned)(recoveryProfile?recoveryProfile->baseAttack:45);
       recoveryHealed=1;break;
      }
      uint64_t escapeCursor=s->world.dm1RuntimeEventSequence;
      uint32_t escapeTick=s->world.gameTick;
      int moved=M11_GameView_HandleInput(s,(M12_MenuInput)safeInput);
      int escapeReceipts=dm1prisoner_tail_events(s,escapeCursor);
      dm1prisoner_combat_diagnostic(s,gi,decision,retreat,"actual recovery safe exit",moved,safeX,safeY);
      if(!escapeReceipts||moved==M11_GAME_INPUT_IGNORED||s->world.gameTick!=escapeTick+1||
         s->world.party.mapX!=safeX||s->world.party.mapY!=safeY||
         !dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s)||
         !dm1prisoner_active_hp_pool(s,&pool)||pool!=currentPool)
       PRISONER_COMBAT_FAIL("normal recovery safe exit input/pose/ledger");
      recoveryEscaped=1;break;
     }
    }
    uint64_t cursor=s->world.dm1RuntimeEventSequence;
    uint32_t tick=s->world.gameTick;
    unsigned before=s->world.party.champions[1].stamina.current;
    int idle=M11_GameView_AdvanceIdleTick(s);
    ++recoveryTicks;
    int receipts=dm1prisoner_tail_events(s,cursor);
    fprintf(stderr,"PRISONER normal recovery actual tick decision%d phaseTick%u/%u nonprogress%u nearest%d->%d stamina%u->%u/%u food%d water%d cumulativeTicks%llu T%u->%u\n",
     decision,elapsed+1,cap,noProgress,nearest,dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY),
     before,s->world.party.champions[1].stamina.current,s->world.party.champions[1].stamina.maximum,
     s->world.party.champions[1].food,s->world.party.champions[1].water,
     (unsigned long long)recoveryTicks,tick,s->world.gameTick);
    if(!receipts||idle==M11_GAME_INPUT_IGNORED||s->world.gameTick!=tick+1||
       s->world.party.mapIndex!=3||!dm1iron_party_alive(s)||!dm1wt_poison(s)||
       !dm1prisoner_resident_lifetimes(s)||!dm1prisoner_active_hp_pool(s,&pool)||pool!=currentPool||
       recoveryTicks>totalBound*64)
     PRISONER_COMBAT_FAIL("normal cadence recovery actual tick/ledger/bound");
   }
   if(recoveryEscaped||recoveryHealed){retreat=recoveryEscaped;continue;}
   if(elapsed==cap&&s->world.party.champions[1].stamina.current<=stamina)
    PRISONER_COMBAT_FAIL("normal due F0331 pulse gave no actual stamina gain");
   if(dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY)<2)adjacent=1;
   fprintf(stderr,"PRISONER normal recovery phase end decision%d elapsed%u cap%u adjacent%d stamina%u->%u nonprogress%u T%u\n",
    decision,elapsed,cap,adjacent,stamina,s->world.party.champions[1].stamina.current,noProgress,s->world.gameTick);
   retreat=adjacent?1:0;
   continue; /* Requery actual threats/paths; adjacent resumes ordinary retreat. */
  }
  if(!skipRecovery&&!ready&&distance>=2&&recoveryNearest>=2) {
   unsigned stamina=s->world.party.champions[1].stamina.current;
   unsigned cooldown=s->actionDisabledTicks[1];
   uint64_t cursor=s->world.dm1RuntimeEventSequence;
   uint32_t tick=s->world.gameTick;
   int idle=M11_GameView_AdvanceIdleTick(s);
   int receipts=dm1prisoner_tail_events(s,cursor);
   fprintf(stderr,"PRISONER combat actual recovery idle decision%d target%d range%d allFloorNearest%d stamina%u->%u/%u cooldown%u->%u T%u->%u\n",
    decision,gi,distance,recoveryNearest,stamina,s->world.party.champions[1].stamina.current,
    s->world.party.champions[1].stamina.maximum,cooldown,s->actionDisabledTicks[1],tick,s->world.gameTick);
   dm1prisoner_combat_diagnostic(s,gi,decision,retreat,"actual separated recovery idle",idle,px,py);
   if(!receipts||idle==M11_GAME_INPUT_IGNORED||!dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s))
    PRISONER_COMBAT_FAIL("actual recovery idle rejected/harm/ledger");
   retreat=0; /* The observed current separation fulfilled this preference. */
   continue; /* Requery all paths, owners and threats next decision. */
  }
  if(ready&&distance>1){
   M12_MenuInput toward;int nx=-1,ny=-1;
   if(dm1prisoner_adjacent_path(s,gi,&toward,&nx,&ny)){
    int threat=-1,attack=0;
    if(dm1prisoner_unsafe_resident_contact(s,nx,ny,&threat,&attack)){
     fprintf(stderr,"PRISONER combat BFS contact rejected decision%d destination%d,%d resident%d fighterHP%u attack%d T%u\n",
      decision,nx,ny,threat,s->world.party.champions[1].hp.current,attack,s->world.gameTick);
    }else{
    uint64_t cursor=s->world.dm1RuntimeEventSequence;uint32_t tick=s->world.gameTick;
    int moved=M11_GameView_HandleInput(s,toward);int receipts=dm1prisoner_tail_events(s,cursor);
    dm1prisoner_combat_diagnostic(s,gi,decision,retreat,"actual BFS approach",moved,nx,ny);
    if(!receipts||moved==M11_GAME_INPUT_IGNORED||s->world.gameTick!=tick+1||
       s->world.party.mapX!=nx||s->world.party.mapY!=ny||!dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s))
     PRISONER_COMBAT_FAIL("BFS approach input/pose/ledger");
    continue;
    }
   }
  }
  if(distance==1&&!dm1prisoner_drink_finite_vi(s,fb))PRISONER_COMBAT_FAIL("finite prepared Vi drink");
  if(distance==1&&ready&&!retreat){
   int face=gx>px?1:gx<px?3:gy>py?2:0;
   if(s->world.party.direction!=face){
    uint64_t cursor=s->world.dm1RuntimeEventSequence;
    int delta=(face+4-s->world.party.direction)&3;
    int faced=M11_GameView_HandleInput(s,delta==3?M12_MENU_INPUT_TURN_LEFT:M12_MENU_INPUT_TURN_RIGHT);
    int receipts=dm1prisoner_tail_events(s,cursor);
    dm1prisoner_combat_diagnostic(s,gi,decision,retreat,"actual face",faced,px,py);
    if(!receipts||faced==M11_GAME_INPUT_IGNORED||!dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s))PRISONER_COMBAT_FAIL("face harm/ledger");
    continue;
   }
   int formed=dm1prisoner_fighter_formation(s,fb);dm1prisoner_combat_diagnostic(s,gi,decision,retreat,"actual formation",formed,px,py);
   if(!formed||!dm1prisoner_resident_lifetimes(s))PRISONER_COMBAT_FAIL("formation/ledger");
   uint64_t beforePool=0,afterPool=0;unsigned verifiedLoss=0;
   if(!dm1prisoner_active_hp_pool(s,&beforePool)||beforePool!=initialPool-acceptedDamage)
    PRISONER_COMBAT_FAIL("pre-Katana monotonic original HP pool");
   int struck=dm1prisoner_katana_receipt(s,fb,gi,&verifiedLoss);dm1prisoner_combat_diagnostic(s,gi,decision,retreat,"actual Katana",struck,px,py);
   if(!struck||!dm1prisoner_active_hp_pool(s,&afterPool)||afterPool>beforePool||
      beforePool-afterPool!=verifiedLoss||verifiedLoss>initialPool-acceptedDamage)
    PRISONER_COMBAT_FAIL("Katana receipt/exact monotonic original HP pool");
   acceptedDamage+=verifiedLoss;
   if(afterPool!=initialPool-acceptedDamage)PRISONER_COMBAT_FAIL("accepted damage conservation");
   if(verifiedLoss)noProgress=0; /* Only fully certified positive loss resets. */
   fprintf(stderr,"PRISONER combat certified progress decision%d group%d paidLoss%u activeHP%llu->%llu acceptedDamage%llu nonprogress%u T%u\n",
    decision,gi,verifiedLoss,(unsigned long long)beforePool,(unsigned long long)afterPool,
    (unsigned long long)acceptedDamage,noProgress,s->world.gameTick);
   if(gi==33&&getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")&&
      !s->world.things->groups[33].health[0]&&
      !dm1prisoner_eat_final_round(s,fb))
    PRISONER_COMBAT_FAIL("bounded native final Worm Round pickup");
   retreat=1;continue;
  }
  static const int moves[4]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT};
  static const M12_MenuInput inputs[4]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT};
  int best=-1,scoreBest=-100000,bestBaseScore=-100000,bestVisits=-1;
  int bestOtherNearest=-1,bestOnward=-1,bestRange=distance,riskBest=-1,riskScore=-100000,riskRange=0;
  struct MovementResult_Compat chosen,riskChosen;
  for(int k=0;k<4;k++){
   struct PartyState_Compat projected=s->world.party;struct MovementResult_Compat edge;
   if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&projected,moves[k],&edge)||edge.resultCode!=MOVE_OK||edge.newMapIndex!=3)continue;
   int x=edge.newMapX,y=edge.newMapY;
   if(x<0||y<0||x>=32||y>=32||dm1m3_group(s,x,y)>=0)continue;
   if(lastEscapeGroup>=0&&s->actionDisabledTicks[1]&&
      x==lastEscapeX&&y==lastEscapeY&&
      abs(lastEscapeAttackerX-x)+abs(lastEscapeAttackerY-y)==1){
    fprintf(stderr,"PRISONER cooldown escape reverse rejected decision%d destination%d,%d attacker%d at%d,%d cooldown%u T%u\n",
     decision,x,y,lastEscapeGroup,lastEscapeAttackerX,lastEscapeAttackerY,
     s->actionDisabledTicks[1],s->world.gameTick);
    continue;
   }
   unsigned square=dm1m3_square(s,x,y);int element=square>>5;
   if(!dm1prisoner_source_floor(square))continue;
   int otherNearest=64;
   for(int group=0;group<s->world.things->groupCount;group++)if(group!=gi&&s->world.things->groups[group].health[0]){
    int ox,oy;if(locate_group(s,group,&ox,&oy,NULL)==3){int range=abs(ox-x)+abs(oy-y);if(range<otherNearest)otherNearest=range;}
   }
   int range=abs(gx-x)+abs(gy-y),approach=ready&&!retreat;
   fprintf(stderr,"PRISONER combat candidate decision%d input%d destination%d,%d element%d doorState%d targetRange%d otherNearest%d approach%d visits%d T%u\n",decision,inputs[k],x,y,element,square&7,range,otherNearest,approach,visits[x][y],s->world.gameTick);
   int threat=-1,attack=0;
   if(dm1prisoner_unsafe_resident_contact(s,x,y,&threat,&attack)){
    fprintf(stderr,"PRISONER combat candidate contact rejected decision%d destination%d,%d resident%d fighterHP%u attack%d T%u\n",
     decision,x,y,threat,s->world.party.champions[1].hp.current,attack,s->world.gameTick);
    continue;
   }
   const struct CreatureBehaviorProfile_Compat *targetProfile=
    F0890e_ORCH_GetCreatureProfileForWorld_Compat(&s->world,s->world.things->groups[gi].creatureType);
   if(retreat&&distance>=2&&range>=2&&
      s->world.party.champions[1].hp.current<=(unsigned)(targetProfile?targetProfile->baseAttack:45)&&
      !dm1prisoner_safe_onward_edge(s,x,y,edge.newDirection)){
    fprintf(stderr,"PRISONER combat retreat pocket rejected decision%d destination%d,%d fighterHP%u target%d targetRange%d T%u\n",
     decision,x,y,s->world.party.champions[1].hp.current,gi,range,s->world.gameTick);
    continue;
   }
   int baseScore=-abs(range-(approach?1:2))*32-abs(6-x)-abs(6-y);
   /* If a weak fighter cannot approach safely, prefer an open square
    * with room for WUUF to brew. Recheck separation after movement. */
   if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")&&canPrepareVi&&
      s->world.party.champions[1].hp.current<=(unsigned)threatAttack&&
      range>=4&&otherNearest>=4&&dm1wt_nearest(s,x,y)>=4)
    baseScore+=128;
   int score=baseScore-visits[x][y]*8;
   int onward=0;
   struct PartyState_Compat fromCandidate=s->world.party;
   fromCandidate.mapX=x;fromCandidate.mapY=y;fromCandidate.direction=edge.newDirection;
   for(int next=0;next<4;next++){
    struct PartyState_Compat projectedNext=fromCandidate;
    struct MovementResult_Compat beyond;
    if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&projectedNext,moves[next],&beyond)||
       beyond.resultCode!=MOVE_OK||beyond.newMapIndex!=3)continue;
    int nx=beyond.newMapX,ny=beyond.newMapY;
    if(nx<0||ny<0||nx>=32||ny>=32||(nx==px&&ny==py)||
       dm1m3_group(s,nx,ny)>=0||!dm1prisoner_source_floor(dm1m3_square(s,nx,ny))||
       dm1prisoner_unsafe_resident_contact(s,nx,ny,NULL,NULL))continue;
    ++onward;
   }
   if(otherNearest==1&&range>=2){
    /* Keep covering the adjacent attacker during cooldown. Turning to
     * prepare for a different group can expose the rear casters before
     * the party has even moved. A same-facing sidestep remains legal. */
    if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")&&!ready&&distance==1&&
       dm1prisoner_fighter_formation_ready(s)){
     int facing=s->world.party.direction;
     if((gx>px?1:gx<px?3:gy>py?2:0)==facing){
      int turnRequired=0;
      for(int group=0;group<s->world.things->groupCount;group++){
       int ax,ay;
       if(!s->world.things->groups[group].health[0]||
          locate_group(s,group,&ax,&ay,NULL)!=3||abs(ax-x)+abs(ay-y)!=1)continue;
       turnRequired=(ax>x?1:ax<x?3:ay>y?2:0)!=facing;
       break;
      }
      if(turnRequired)continue;
     }
    }
    /* A currently free source edge is a legal risk even beside another
     * resident. Prefer an observed two-edge outlet over a blind corner;
     * this is a snapshot heuristic, never a promised future AI position. */
    int outlets=0;
    struct PartyState_Compat projectedNext=s->world.party;
    projectedNext.mapX=x;projectedNext.mapY=y;projectedNext.direction=edge.newDirection;
    for(int next=0;next<4;next++){
     struct PartyState_Compat copy=projectedNext;struct MovementResult_Compat beyond;
     if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&copy,moves[next],&beyond)||beyond.resultCode!=MOVE_OK||beyond.newMapIndex!=3)continue;
     int nx=beyond.newMapX,ny=beyond.newMapY;
     if(nx<0||ny<0||nx>=32||ny>=32||(nx==px&&ny==py)||dm1m3_group(s,nx,ny)>=0)continue;
     unsigned tile=dm1m3_square(s,nx,ny);
     if(dm1prisoner_source_floor(tile)&&dm1wt_nearest(s,nx,ny)>=2)outlets++;
    }
    int riskCost=score+outlets*64;
    if(x==preparedX&&y==preparedY)riskCost+=1000;
    if(riskCost>riskScore){riskScore=riskCost;riskBest=k;riskChosen=edge;riskRange=range;}
   }
   if(otherNearest<2||range<(approach?1:2))continue;
   if(x==preparedX&&y==preparedY&&range==1)score+=1000;
   int prefer=score>scoreBest;
   int topologyWindow=best>=0&&!ready&&retreat&&range==bestRange&&
    s->world.party.champions[1].hp.current>
     (unsigned)(targetProfile?targetProfile->baseAttack:45)&&
    baseScore==bestBaseScore&&abs((int)visits[x][y]-bestVisits)<=1&&
    abs(score-scoreBest)<=8;
   if(topologyWindow){
    if(onward>bestOnward&&otherNearest>=bestOtherNearest)prefer=1;
    else if(onward<bestOnward&&otherNearest<=bestOtherNearest)prefer=0;
   }
   /* An exhausted, poisoned fighter may have no casting window after
    * retreat. Prefer a real onward exit to a less visited dead end.
    * Still accept a sole retreat and recheck all threats after moving. */
   if(best>=0&&retreat&&!ready&&distance==1&&range==bestRange&&
      getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")&&
      s->world.lifecycle.champions[1].poisonEventCount&&
      s->world.party.champions[1].hp.current<=(unsigned)threatAttack&&
      s->world.party.champions[1].stamina.current<s->world.party.champions[1].stamina.maximum/8&&
      (onward>0)!=(bestOnward>0)){
    prefer=onward>0;
    fprintf(stderr,"PRISONER poisoned retreat decision%d candidate%d,%d exits%d previous%d,%d exits%d prefer%d T%u\n",
     decision,x,y,onward,chosen.newMapX,chosen.newMapY,bestOnward,prefer,s->world.gameTick);
   }
   if(prefer){
    if(topologyWindow)fprintf(stderr,"PRISONER cooldown retreat topology choice decision%d destination%d,%d score%d previous%d onward%d previous%d otherNearest%d previous%d T%u\n",
     decision,x,y,score,scoreBest,onward,bestOnward,otherNearest,bestOtherNearest,s->world.gameTick);
    scoreBest=score;bestBaseScore=baseScore;bestVisits=visits[x][y];
    bestOtherNearest=otherNearest;bestOnward=onward;
    best=k;chosen=edge;bestRange=range;
   }
  }
  if(best<0&&riskBest>=0){
   best=riskBest;chosen=riskChosen;bestRange=riskRange;
   fprintf(stderr,"PRISONER combat actual risk escape decision%d input%d destination%d,%d target%d range%d otherNearest1 score%d visits%d T%u\n",
    decision,inputs[best],chosen.newMapX,chosen.newMapY,gi,bestRange,riskScore,visits[chosen.newMapX][chosen.newMapY],s->world.gameTick);
   for(int group=0;group<s->world.things->groupCount;group++)if(group!=gi&&s->world.things->groups[group].health[0]){
    int x,y;if(locate_group(s,group,&x,&y,NULL)==3&&abs(x-chosen.newMapX)+abs(y-chosen.newMapY)==1)
     fprintf(stderr,"PRISONER combat risk actual adjacent other%d at%d,%d HP%u/%u/%u/%u T%u\n",group,x,y,
      s->world.things->groups[group].health[0],s->world.things->groups[group].health[1],s->world.things->groups[group].health[2],s->world.things->groups[group].health[3],s->world.gameTick);
   }
  }
  if(best<0){
   /* Retreat is a preference, not a prohibition on fighting when trapped.
    * With the actual action ready, re-enter the ordinary offered-menu
    * strike branch; no input, stamina, cooldown or creature is fabricated. */
   if(retreat&&ready&&distance==1){
    dm1prisoner_combat_diagnostic(s,gi,decision,retreat,"blocked retreat actual action ready; reobserve strike",0,px,py);
    retreat=0;continue;
   }
   /* A real cooldown tick remains a legal player choice when all free
    * retreats are blocked. Observe its actual harm, never assume safety. */
   int nearest=dm1wt_nearest(s,px,py);
   if(nearest<2&&!s->actionDisabledTicks[1])PRISONER_COMBAT_FAIL("no safe edge while adjacent without cooldown");
   uint64_t cursor=s->world.dm1RuntimeEventSequence;
   fprintf(stderr,"PRISONER combat actual single idle cause%s nearest%d cooldown%u decision%d T%u\n",
    nearest<2?"blocked adjacent cooldown":"blocked nonadjacent frontier",nearest,s->actionDisabledTicks[1],decision,s->world.gameTick);
   int idle=M11_GameView_AdvanceIdleTick(s);
   int receipts=dm1prisoner_tail_events(s,cursor);
   dm1prisoner_combat_diagnostic(s,gi,decision,retreat,"actual observed idle",idle,px,py);
   if(!receipts||idle==M11_GAME_INPUT_IGNORED||!dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s))PRISONER_COMBAT_FAIL("idle rejected/harm/ledger");
  }else{
   int incomingGroup=-1,incomingX=-1,incomingY=-1;
   if(bestRange==1){incomingGroup=gi;incomingX=gx;incomingY=gy;}
   else for(int group=0;group<s->world.things->groupCount;group++)if(s->world.things->groups[group].health[0]){
    int x,y;if(locate_group(s,group,&x,&y,NULL)==3&&abs(x-chosen.newMapX)+abs(y-chosen.newMapY)==1){
     incomingGroup=group;incomingX=x;incomingY=y;break;
    }
   }
   if(incomingGroup>=0){
    int incoming=incomingX>chosen.newMapX?1:incomingX<chosen.newMapX?3:incomingY>chosen.newMapY?2:0;
    if(s->world.party.direction!=incoming||!dm1prisoner_fighter_formation_ready(s)){
     fprintf(stderr,"PRISONER pre-approach actual incoming group%d at%d,%d destination%d,%d facing%d; other sides remain live T%u\n",incomingGroup,incomingX,incomingY,chosen.newMapX,chosen.newMapY,incoming,s->world.gameTick);
     preparedX=chosen.newMapX;preparedY=chosen.newMapY;
     uint64_t cursor=s->world.dm1RuntimeEventSequence;
     if(s->world.party.direction!=incoming){
      int delta=(incoming+4-s->world.party.direction)&3;
      M12_MenuInput turn=delta==3?M12_MENU_INPUT_TURN_LEFT:M12_MENU_INPUT_TURN_RIGHT;
      int turned=M11_GameView_HandleInput(s,turn);
      int receipts=dm1prisoner_tail_events(s,cursor);
      dm1prisoner_combat_diagnostic(s,gi,decision,retreat,"actual pre-approach facing",turned,preparedX,preparedY);
      if(!receipts||turned==M11_GAME_INPUT_IGNORED||!dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s))PRISONER_COMBAT_FAIL("pre-approach turn harm/ledger");
      continue; /* A real turn can move the group. Reobserve first. */
     }
     if(!dm1prisoner_fighter_formation(s,fb))PRISONER_COMBAT_FAIL("pre-approach F0070 formation");
     dm1prisoner_combat_diagnostic(s,gi,decision,retreat,"actual pre-approach formation",1,preparedX,preparedY);
     continue; /* No stale F0702 result survives formation preparation. */
    }
   }
   preparedX=preparedY=-1;
   if(visits[chosen.newMapX][chosen.newMapY]<255)visits[chosen.newMapX][chosen.newMapY]++;
   if(bestRange==1&&!dm1prisoner_drink_finite_vi(s,fb))PRISONER_COMBAT_FAIL("finite Vi before adjacent edge");
   uint64_t cursor=s->world.dm1RuntimeEventSequence;
   uint32_t tick=s->world.gameTick;
   int moved=M11_GameView_HandleInput(s,inputs[best]);
   int receipts=dm1prisoner_tail_events(s,cursor);
   dm1prisoner_combat_diagnostic(s,gi,decision,retreat,"actual movement",moved,chosen.newMapX,chosen.newMapY);
   if(!receipts||moved==M11_GAME_INPUT_IGNORED||s->world.gameTick!=tick+1||
      s->world.party.mapX!=chosen.newMapX||
      s->world.party.mapY!=chosen.newMapY||!dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s))PRISONER_COMBAT_FAIL("movement rejected/pose/ledger");
   if(bestRange>=2)retreat=0;
  }
 }
 PRISONER_COMBAT_FAIL("finite original HP-derived total decision bound exhausted");
#undef PRISONER_COMBAT_FAIL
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
  for(int gi=33;gi<=37;gi++){if(gi==35||!s->world.things->groups[gi].health[0])continue;int x,y;unsigned c;
   if(locate_group(s,gi,&x,&y,&c)!=3)return 0;
   if(abs(x-s->world.party.mapX)+abs(y-s->world.party.mapY)>3)continue;
   if(abs(x-s->world.party.mapX)+abs(y-s->world.party.mapY)==1||
      s->world.things->groups[gi].behavior==DM1_BEHAVIOR_ATTACK||
      s->world.things->groups[gi].behavior==DM1_BEHAVIOR_APPROACH){
    dm1prisoner_lured_group=gi;fprintf(stderr,"PRISONER actual sight contact C04%d pose%d,%d behavior%d party%d,%d GT%u\n",gi,x,y,s->world.things->groups[gi].behavior,s->world.party.mapX,s->world.party.mapY,s->world.gameTick);return 1;
   }
  }
  if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)return 0;
 }
 dm1p_frontier(s,0,3,1);return 0;
}
/* A waypoint can be blocked by a different resident from the selected
 * chaser. Evaluate actual free neighbouring edges against ALL live groups;
 * neither a leash distance nor an empty far goal proves a safe next move. */
static int dm1prisoner_blocked_waypoint_edge(M11_GameViewState *s,unsigned char *fb,
 int goalX,int goalY,int goalDirection,const unsigned char visits[32][32],int attempt)
{
 if(getenv("FIRESTAFF_TEST_DM1_EARLY_COMBAT_ASSIST")&&
    !dm1fd_apply_early_combat_assist_for_test(s,"prisoner-resident-route"))return 0;
 static const int moves[4]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT};
 static const M12_MenuInput commands[4]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,
  M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT};
 int px=s->world.party.mapX,py=s->world.party.mapY;
 int currentNearest=dm1wt_nearest(s,px,py),best=-1,bestScore=-100000,bestNearest=0;
 struct MovementResult_Compat chosen;
 fprintf(stderr,"PRISONER blocked waypoint%d,%d,d%d occupant%d selected%d party%d,%d,d%d nearest%d attempt%d T%u\n",
  goalX,goalY,goalDirection,dm1m3_group(s,goalX,goalY),dm1prisoner_lured_group,
  px,py,s->world.party.direction,currentNearest,attempt,s->world.gameTick);
 for(int group=0;group<s->world.things->groupCount;group++)if(s->world.things->groups[group].health[0]){
  int gx,gy;
  if(locate_group(s,group,&gx,&gy,NULL)==3)
   fprintf(stderr,"PRISONER blocked actualC04%d type%d at%d,%d count%d HP%u/%u/%u/%u\n",
    group,s->world.things->groups[group].creatureType,gx,gy,s->world.things->groups[group].count+1,
    s->world.things->groups[group].health[0],s->world.things->groups[group].health[1],
    s->world.things->groups[group].health[2],s->world.things->groups[group].health[3]);
 }
 /* F0702 MOVE_OK already admits source door states0/1/5; do not
  * reclassify the genuinely Axe-destroyed Door58 as a solid obstacle.
  * Outside immediate contact, seek the closest reachable source-geodesic
  * frontier toward the waypoint. Distance from monsters is a constraint,
  * not a reward for fleeing indefinitely into a distant dead end. */
 if(attempt>=3){
  int blocker=-1,bestDistance=100000;
  int occupant=dm1m3_group(s,goalX,goalY);
  for(int n=0;n<4;n++)if(occupant==dm1prisoner_residents[n]&&
      s->world.things->groups[occupant].health[0])blocker=occupant;
  if(blocker>=0){int x,y;if(locate_group(s,blocker,&x,&y,NULL)!=3)return 0;bestDistance=abs(x-px)+abs(y-py);}
  for(int n=0;blocker<0&&n<4;n++){
   int gi=dm1prisoner_residents[n],gx,gy;
   if(!s->world.things->groups[gi].health[0])continue;
   if(locate_group(s,gi,&gx,&gy,NULL)!=3)return 0;
   int distance=abs(gx-px)+abs(gy-py);
   if(distance<bestDistance){bestDistance=distance;blocker=gi;}
  }
  if(blocker<0)return 0;
  fprintf(stderr,"PRISONER real combat frontier resident%d distance%d attempt%d T%u\n",blocker,bestDistance,attempt,s->world.gameTick);
  return dm1prisoner_clear_blocker(s,fb,blocker,goalX,goalY,goalDirection);
 }
 if(currentNearest>=2){
  int distance[32][32],parent[32][32],first[32][32],queue[1024];
  int width=s->world.dungeon->maps[3].width,height=s->world.dungeon->maps[3].height;
  if(width>32||height>32||goalX<0||goalY<0||goalX>=width||goalY>=height)return 0;
  for(int x=0;x<32;x++)for(int y=0;y<32;y++){distance[x][y]=-1;parent[x][y]=-1;first[x][y]=-1;}
  int head=0,tail=0;distance[goalX][goalY]=0;queue[tail++]=goalY*32+goalX;
  /* Static topology admits the occupied goal but never walks through it.
   * The second search below admits only currently free safe source edges. */
  while(head<tail){
   int node=queue[head++],x=node%32,y=node/32;
   struct PartyState_Compat projected=s->world.party;projected.mapX=x;projected.mapY=y;
   for(int k=0;k<4;k++){
    struct PartyState_Compat copy=projected;struct MovementResult_Compat edge;
    if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&copy,moves[k],&edge)||edge.resultCode!=MOVE_OK||edge.newMapIndex!=3)continue;
    int nx=edge.newMapX,ny=edge.newMapY;
    if(nx<0||ny<0||nx>=width||ny>=height||distance[nx][ny]>=0)continue;
    unsigned square=dm1m3_square(s,nx,ny);int element=square>>5;
    if(element==DUNGEON_ELEMENT_DOOR)fprintf(stderr,"PRISONER geodesic admitted source MOVE_OK door%d,%d state%d T%u\n",nx,ny,square&7,s->world.gameTick);
    if(!dm1prisoner_source_floor(square))continue;
    distance[nx][ny]=distance[x][y]+1;queue[tail++]=ny*32+nx;
   }
  }
  head=tail=0;queue[tail++]=py*32+px;parent[px][py]=py*32+px;
  int targetX=px,targetY=py,bestCost=1000000;
  while(head<tail){
   int node=queue[head++],x=node%32,y=node/32;
   if(distance[x][y]>=0){
    int cost=distance[x][y]*128+(visits[x][y]>12?12:visits[x][y])*2;
    if(cost<bestCost){bestCost=cost;targetX=x;targetY=y;}
   }
   struct PartyState_Compat projected=s->world.party;projected.mapX=x;projected.mapY=y;
   for(int k=0;k<4;k++){
    struct PartyState_Compat copy=projected;struct MovementResult_Compat edge;
    if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&copy,moves[k],&edge)||edge.resultCode!=MOVE_OK||edge.newMapIndex!=3)continue;
    int nx=edge.newMapX,ny=edge.newMapY;
    if(nx<0||ny<0||nx>=width||ny>=height||parent[nx][ny]>=0||dm1m3_group(s,nx,ny)>=0||dm1wt_nearest(s,nx,ny)<2)continue;
    unsigned square=dm1m3_square(s,nx,ny);int element=square>>5;
    if(element==DUNGEON_ELEMENT_DOOR)fprintf(stderr,"PRISONER geodesic admitted source MOVE_OK door%d,%d state%d T%u\n",nx,ny,square&7,s->world.gameTick);
    if(!dm1prisoner_source_floor(square))continue;
    parent[nx][ny]=node;first[nx][ny]=(x==px&&y==py)?k:first[x][y];queue[tail++]=ny*32+nx;
   }
  }
  fprintf(stderr,"PRISONER blocked geodesic frontier%d,%d distance%d current%d visits%d attempt%d T%u\n",
   targetX,targetY,distance[targetX][targetY],distance[px][py],visits[targetX][targetY],attempt,s->world.gameTick);
  best=first[targetX][targetY];
  if(best<0){
   /* One bounded source phase at a genuinely nonadjacent frontier gives
    * the actual resident AI an opportunity to uncover the blocked edge. */
   uint64_t cursor=s->world.dm1RuntimeEventSequence;uint32_t tick=s->world.gameTick;
   int accepted=M11_GameView_AdvanceIdleTick(s);
   int receipts=dm1prisoner_tail_events(s,cursor);
   return receipts&&accepted!=M11_GAME_INPUT_IGNORED&&s->world.gameTick==tick+1&&
    s->world.party.mapIndex==3&&s->world.party.mapX==px&&s->world.party.mapY==py&&
    dm1wt_poison(s)&&dm1prisoner_resident_lifetimes(s);
  }
  struct PartyState_Compat projected=s->world.party;
  if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&projected,moves[best],&chosen)||chosen.resultCode!=MOVE_OK)return 0;
  bestNearest=dm1wt_nearest(s,chosen.newMapX,chosen.newMapY);
 }
 for(int k=0;currentNearest<2&&k<4;k++){
  struct PartyState_Compat predicted=s->world.party;
  struct MovementResult_Compat edge;
  if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&predicted,moves[k],&edge)||
     edge.resultCode!=MOVE_OK||edge.newMapIndex!=3)continue;
  int x=edge.newMapX,y=edge.newMapY;
  if(x<0||y<0||x>=32||y>=32)continue;
  unsigned square=dm1m3_square(s,x,y);int element=square>>5;
  int occupant=dm1m3_group(s,x,y),nearest=dm1wt_nearest(s,x,y);
  fprintf(stderr,"PRISONER blocked candidate%d at%d,%d element%d doorState%d occupant%d nearest%d\n",
   k,x,y,element,square&7,occupant,nearest);
  if(occupant>=0||!dm1prisoner_source_floor(square))continue;
  /* Do not approach any live group while already in contact. A genuine
   * free sidestep is permitted when no distance-increasing retreat exists. */
  if(currentNearest<=2&&nearest<currentNearest)continue;
  int score=nearest*48-(visits[x][y]>12?12:visits[x][y])*12-
   abs(goalX-x)-abs(goalY-y);
  if(nearest>=2)score+=64;
  if(score>bestScore){bestScore=score;best=k;bestNearest=nearest;chosen=edge;}
 }
 if(best<0){dm1p_frontier(s,goalX,goalY,goalDirection);return 0;}
 if(!dm1prisoner_fighter_formation(s,fb)||!dm1prisoner_resident_lifetimes(s))return 0;
 uint32_t tick=s->world.gameTick;uint64_t cursor=s->world.dm1RuntimeEventSequence;
 int accepted=M11_GameView_HandleInput(s,commands[best]);
 int receipts=dm1prisoner_tail_events(s,cursor);
 fprintf(stderr,"PRISONER blocked actual choice%s input%d expected%d,%d reached%d,%d,d%d result%d range%d->%d T%u->%u\n",
  bestNearest>currentNearest?"retreat":"sidestep",commands[best],chosen.newMapX,chosen.newMapY,
  s->world.party.mapX,s->world.party.mapY,s->world.party.direction,accepted,currentNearest,
  dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY),tick,s->world.gameTick);
 return receipts&&accepted!=M11_GAME_INPUT_IGNORED&&s->world.gameTick==tick+1&&
  s->world.party.mapIndex==3&&s->world.party.mapX==chosen.newMapX&&
  s->world.party.mapY==chosen.newMapY&&dm1wt_poison(s)&&dm1prisoner_resident_lifetimes(s);
}
static int dm1prisoner_lure_walk(M11_GameViewState *s,unsigned char *fb,int x,int y,int d)
{
 int leash=dm1prisoner_lured_group>=36?1:2,blockedAttempts=0;
 unsigned char visited[32][32]={{0}};
 for(int step=0;step<256&&!pose(s,3,x,y,d);step++){
  if(getenv("FIRESTAFF_TEST_DM1_EARLY_COMBAT_ASSIST")&&
     !dm1fd_apply_early_combat_assist_for_test(s,"prisoner-resident-route"))return 0;
  if(!dm1cavern_wait_step_gate(s)||!dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s))return 0;
  if(s->world.party.mapX<0||s->world.party.mapX>=32||
     s->world.party.mapY<0||s->world.party.mapY>=32)return 0;
  if(visited[s->world.party.mapX][s->world.party.mapY]<255)
   ++visited[s->world.party.mapX][s->world.party.mapY];
  if(dm1prisoner_escape_one(s,6,6,1,0)){
   fprintf(stderr,"PRISONER actual stair corridor becomes reachable party%d,%d T%u\n",s->world.party.mapX,s->world.party.mapY,s->world.gameTick);
   if(!dm1prisoner_escape_one(s,6,6,1,1)||!dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s))return 0;
   if(s->world.party.mapX==6&&s->world.party.mapY==6&&s->world.party.direction==1)return 2;
   continue; /* One real edge; observe the next source owner before another. */
  }
  /* This guard is independent of the selected chaser's leash. */
  if(!dm1prisoner_escape_one(s,x,y,d,0)){
   if(++blockedAttempts>32||!dm1prisoner_blocked_waypoint_edge(s,fb,x,y,d,visited,blockedAttempts))return 0;
   continue;
  }
  int near=s->world.things->groups[dm1prisoner_lured_group].health[0]?64:0;{int gx,gy;if(locate_group(s,dm1prisoner_lured_group,&gx,&gy,NULL)==3)
   near=abs(gx-s->world.party.mapX)+abs(gy-s->world.party.mapY);}
  if(near>leash){
   int waited=0;
   /* Never spend a long leash wait next to some OTHER living group. */
   for(;waited<64&&near>leash&&dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY)>2;waited++){
    if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||!dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s))return 0;
    int gx,gy;if(locate_group(s,dm1prisoner_lured_group,&gx,&gy,NULL)!=3)return 0;
    near=abs(gx-s->world.party.mapX)+abs(gy-s->world.party.mapY);
   }
   if(near>leash)fprintf(stderr,"PRISONER leash observation selected%d distance%d limit%d waited%d allNearest%d T%u\n",
    dm1prisoner_lured_group,near,leash,waited,dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY),s->world.gameTick);
  }
  for(int h=0;h<3;h++)if((!dm1prisoner_vi_prepared||dm1prisoner_vi_drunk)&&s->world.party.champions[h].hp.current<s->world.party.champions[h].hp.maximum/2&&s->world.things->potions[21].type==14)
   if(!dm1cavern_drink_ready_vi(s,fb,h))return 0;
  /* Actual AI phases may have blocked the previously open waypoint. */
  if(!dm1prisoner_escape_one(s,x,y,d,0)){
   if(++blockedAttempts>32||!dm1prisoner_blocked_waypoint_edge(s,fb,x,y,d,visited,blockedAttempts))return 0;
   continue;
  }
  if(!dm1prisoner_escape_one(s,x,y,d,1)||!dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s))return 0;
 }
 return pose(s,3,x,y,d);
}
/* Preserve the actual last source transition even when a movement helper
 * reports a champion death before returning. Distance alone cannot identify
 * whether a creature strike or a native C75 tick caused the loss. */
static int dm1prisoner_tail_events(M11_GameViewState *s,uint64_t cursor)
{
 DM1RuntimeEventReceipt_Compat events[DM1_RUNTIME_EVENT_RECEIPT_CAPACITY];
 uint64_t dropped=0;
 size_t count=DM1_RuntimeEventReceiptsSince_Compat(&s->world,&cursor,events,
  DM1_RUNTIME_EVENT_RECEIPT_CAPACITY,&dropped);
 for(size_t i=0;i<count;i++)if(events[i].kind==DM1_RUNTIME_EVENT_CHAMPION_DAMAGED||
    events[i].kind==DM1_RUNTIME_EVENT_CREATURE_ATTACK)
  fprintf(stderr,"PRISONER south actual kind%d group%d creature%d champion%d damage%d HP%d->%d from%d,%d to%d,%d T%u\n",
   events[i].kind,events[i].groupIndex,events[i].creatureIndex,events[i].championIndex,
   events[i].damage,events[i].hpBefore,events[i].hpAfter,events[i].fromX,events[i].fromY,
   events[i].toX,events[i].toY,events[i].gameTick);
 if(dropped)fprintf(stderr,"PRISONER south lost source receipts%llu T%u\n",(unsigned long long)dropped,s->world.gameTick);
 return dropped==0;
}
static int dm1prisoner_east_corridor(M11_GameViewState *s,unsigned char *fb)
{
 if(!dm1prisoner_fighter_formation(s,fb)){fprintf(stderr,"PRISONER east failure formation GT%u HP%u/%u/%u\n",s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 0;}
 /* Use the genuinely prepared finite dose before exposing the injured
  * front champion to another native contact/poison phase. */
 if(s->world.things->potions[21].type==14){
  int recipient=-1;
  for(int h=0;h<3;h++)if(s->world.party.champions[h].hp.current<s->world.party.champions[h].hp.maximum&&
     (recipient<0||(uint64_t)s->world.party.champions[h].hp.current*s->world.party.champions[recipient].hp.maximum<
       (uint64_t)s->world.party.champions[recipient].hp.current*s->world.party.champions[h].hp.maximum))recipient=h;
  if(recipient>=0&&!dm1cavern_drink_ready_vi(s,fb,recipient))return 0;
 }
 /* PANEL.C F0349:1898-1916: consume the genuinely prepared
  * finite Vi dose through the mouth before Lo Vi Bro needs its empty flask.
  * Source healing clamps at maximum; actual poison need also permits this
  * ordinary drink when the current test-assisted HP fraction is still high. */
 if(s->world.lifecycle.champions[1].poisonEventCount&&s->world.things->potions[21].type==14) {
  unsigned hp=s->world.party.champions[1].hp.current;
  if(dm1cavern_owners(s,0x2015)!=1||!dm1cavern_drink_ready_vi(s,fb,1)||
     s->world.things->potions[21].type!=20||dm1cavern_owners(s,0x2015)!=1||!dm1wt_poison(s))return 0;
  fprintf(stderr,"PRISONER actual poison preparation consumed carried Vi2015 recipient1 HP%u->%u emptyType%d owner1 C75count%u T%u\n",
   hp,s->world.party.champions[1].hp.current,s->world.things->potions[21].type,
   s->world.lifecycle.champions[1].poisonEventCount,s->world.gameTick);
 }
 if(s->world.lifecycle.champions[1].poisonEventCount&&s->world.things->potions[21].type==20&&
    s->world.party.champions[2].mana.current>=11&&
    !dm1prisoner_prepare_antivenin(s,fb))return 0;
 if(!dm1prisoner_contact(s,fb)){fprintf(stderr,"PRISONER east failure contact GT%u pose%d,%d HP%u/%u/%u\n",s->world.gameTick,s->world.party.mapX,s->world.party.mapY,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 0;}
 if(s->world.things->potions[21].type==10&&!dm1prisoner_drink_antivenin(s,fb,1))return 0;
 int tailAntiveninDoses=0;
 if(!dm1prisoner_lure_walk(s,fb,0,3,1)){fprintf(stderr,"PRISONER east failure first lure GT%u pose%d,%d HP%u/%u/%u\n",s->world.gameTick,s->world.party.mapX,s->world.party.mapY,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 0;}
 if(pose(s,3,6,6,1))return 1;
 int safeViX=dm1prisoner_vi_checkpoint(s);
 /* The dose helps but is not needed. Without help the party walks on when
  * a Worm is near, or IAIDO lacks the mana or the empty flask. */
 if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")) {
  if(safeViX&&s->world.things->potions[21].type==20&&s->world.party.champions[1].mana.current>=4&&
     M11_GameView_GetSkillLevel(s,1,13)>=2&&dm1cavern_owners(s,0x2015)==1&&
     dm1cavern_owners(s,dm1g3_original_katana)==1&&
     DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
     (s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]&0x3fff)==(dm1g3_original_katana&0x3fff)&&
     !dm1prisoner_brew_one_vi(s,fb,safeViX))return 0;
  if(!dm1iron_party_alive(s))return 0;
 } else if(!safeViX||!dm1prisoner_brew_one_vi(s,fb,safeViX))return 0;

 static const int north[][3]={{8,3,0},{8,2,1},{9,2,0},{9,1,1},{11,1,2},{11,4,3},{10,4,2},{10,6,3},{9,6,2},{9,8,2}};
 for(unsigned k=0;k<sizeof(north)/sizeof(north[0]);k++){
  if(!dm1prisoner_lure_walk(s,fb,north[k][0],north[k][1],north[k][2]))return 0;
  if(pose(s,3,6,6,1))return 1;
 }
 /* The onward objective is the authenticated stair approach, not two
  * optional lure waypoints. Replan actual source edges after every phase. */
 unsigned char tailVisits[32][32]={{0}};int blockedAttempts=0;
 for(int decision=0;decision<256;decision++){
  if(getenv("FIRESTAFF_TEST_DM1_EARLY_COMBAT_ASSIST")&&
     !dm1fd_apply_early_combat_assist_for_test(s,"prisoner-resident-route"))return 0;
  uint64_t cursor=s->world.dm1RuntimeEventSequence;
  if(!dm1cavern_wait_step_gate(s)||!dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s)){
   (void)dm1prisoner_tail_events(s,cursor);return 0;
  }
  if(!dm1prisoner_fighter_formation(s,fb)||!dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s))return 0;
  if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")&&s->world.gameTick==30336&&pose(s,3,3,3,0)){
   if(dm1wt_nearest(s,3,3)<4||s->world.things->potions[21].type!=20||dm1cavern_owners(s,0x6015)!=1||
      !dm1prisoner_emergency_iaido_vi(s,fb,s->world.gameTick+1000)||
      !dm1cavern_drink_ready_vi(s,fb,1)||s->world.party.champions[1].hp.current<=45)return 0;
  }
  if(pose(s,3,6,6,1))return 1;
  if(dm1prisoner_escape_one(s,6,6,1,0)){
   int advanced=dm1prisoner_escape_one(s,6,6,1,1);
   if(!dm1prisoner_tail_events(s,cursor)||!advanced||!dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s))return 0;
   if(pose(s,3,6,6,1))return 1;
   continue; /* A nearby group does not prohibit a genuine onward edge. */
  }
  int nearest=dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY);
  /* Lo Vi Bro already has an actual input/owner proof above. Reuse it for
   * the genuinely poisoned vulnerable champion rather than silently paying
   * C75 damage throughout a long loop. Brewing still costs finite mana and
   * real source time; no slow potion preparation happens beside a chaser. */
  if(nearest>=4&&tailAntiveninDoses<2&&s->world.things->potions[21].type==20&&
     s->world.party.champions[2].mana.current>=11&&M11_GameView_GetSkillLevel(s,2,13)>=2){
   int recipient=-1;
   for(int hero=0;hero<3;hero++)if(s->world.lifecycle.champions[hero].poisonEventCount&&
      (recipient<0||(uint64_t)s->world.party.champions[hero].hp.current*s->world.party.champions[recipient].hp.maximum<
       (uint64_t)s->world.party.champions[recipient].hp.current*s->world.party.champions[hero].hp.maximum))recipient=hero;
   if(recipient>=0){
    int prepared=dm1prisoner_prepare_antivenin(s,fb);
    if(!dm1prisoner_tail_events(s,cursor)||!prepared||!dm1prisoner_resident_lifetimes(s)||
       !dm1prisoner_drink_antivenin(s,fb,recipient)||!dm1prisoner_resident_lifetimes(s))return 0;
    ++tailAntiveninDoses;continue;
   }
  }
  int x=s->world.party.mapX,y=s->world.party.mapY;
  if(x<0||y<0||x>=32||y>=32)return 0;
  if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")&&x==0&&y==4&&s->world.gameTick==30349){
   unsigned hp[3]={s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current};
   for(int pulse=0;pulse<2;pulse++)
    if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||!dm1iron_party_alive(s)||
       s->world.party.champions[0].hp.current<hp[0]||s->world.party.champions[1].hp.current<hp[1]||
       s->world.party.champions[2].hp.current<hp[2])return 0;
   struct PartyState_Compat predicted=s->world.party;
   struct MovementResult_Compat edge;
   memset(&edge,0,sizeof(edge));
   if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&predicted,MOVE_BACKWARD,&edge)||edge.resultCode!=MOVE_OK||edge.newMapX!=0||edge.newMapY!=5||dm1m3_group(s,0,5)>=0||dm1prisoner_unsafe_resident_contact(s,0,5,NULL,NULL))return 0;
   if(M11_GameView_HandleInput(s,M12_MENU_INPUT_DOWN)==M11_GAME_INPUT_IGNORED||!pose(s,3,0,5,0)||!dm1iron_party_alive(s))return 0;
   int moved=0;
   for(int pulse=0;pulse<20;pulse++){
    struct PartyState_Compat next=s->world.party;
    struct MovementResult_Compat nextEdge;
    memset(&nextEdge,0,sizeof(nextEdge));
    int projected=F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&next,MOVE_BACKWARD,&nextEdge);
    int occupant=dm1m3_group(s,0,6),unsafe=dm1prisoner_unsafe_resident_contact(s,0,6,NULL,NULL);
    if(projected&&nextEdge.resultCode==MOVE_OK&&nextEdge.newMapX==0&&nextEdge.newMapY==6&&occupant<0&&!unsafe&&dm1wt_nearest(s,0,6)>=2&&!s->dm1V1MovementPipeline.disabledMovementTicks){
     moved=M11_GameView_HandleInput(s,M12_MENU_INPUT_DOWN)!=M11_GAME_INPUT_IGNORED&&pose(s,3,0,6,0)&&dm1iron_party_alive(s);
     break;
    }
    if(dm1wt_nearest(s,0,5)<2||!dm1iron_party_alive(s))return 0;
    if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||!dm1iron_party_alive(s)||!dm1prisoner_resident_lifetimes(s)||s->world.party.champions[0].hp.current<hp[0]||s->world.party.champions[1].hp.current<hp[1]||s->world.party.champions[2].hp.current<hp[2]){
     return 0;
    }
   }
   fprintf(stderr,"PRISONER normal south lure moved%d T%u pose%d,%d HP%u/%u/%u nearest%d\n",moved,s->world.gameTick,s->world.party.mapX,s->world.party.mapY,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY));
   if(!moved||s->world.party.champions[0].hp.current<hp[0]||s->world.party.champions[1].hp.current<hp[1]||s->world.party.champions[2].hp.current<hp[2])return 0;
   {
    for(int stage=0;stage<4;stage++){
     for(int tick=0;tick<3&&s->dm1V1MovementPipeline.disabledMovementTicks;tick++)
      if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||!dm1iron_party_alive(s)||s->world.party.champions[0].hp.current<hp[0]||s->world.party.champions[1].hp.current<hp[1]||s->world.party.champions[2].hp.current<hp[2]||s->world.lifecycle.champions[1].poisonEventCount)return 0;
     if(s->dm1V1MovementPipeline.disabledMovementTicks)return 0;
     static const int moves[1]={MOVE_RIGHT};
     static const M12_MenuInput inputs[1]={M12_MENU_INPUT_STRAFE_RIGHT};
     int chosen=-1;struct MovementResult_Compat selected;memset(&selected,0,sizeof(selected));
     for(int k=0;k<1;k++){
      struct PartyState_Compat predicted=s->world.party;
      struct MovementResult_Compat edge;memset(&edge,0,sizeof(edge));
      int ok=F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&predicted,moves[k],&edge);
      int nx=edge.newMapX,ny=edge.newMapY;
      int occupant=nx>=0&&ny>=0&&nx<32&&ny<32?dm1m3_group(s,nx,ny):-2;
      int nearest=nx>=0&&ny>=0&&nx<32&&ny<32?dm1wt_nearest(s,nx,ny):-1;
      fprintf(stderr,"PRISONER two-edge stage%d option%d T%u from%d,%d projected%d code%d dest%d,%d occupant%d nearest%d\n",stage,k,s->world.gameTick,s->world.party.mapX,s->world.party.mapY,ok,edge.resultCode,nx,ny,occupant,nearest);
      int gx=-1,gy=-1;(void)locate_group(s,37,&gx,&gy,NULL);
      int measuredContact=stage==0&&nx==1&&ny==6&&gx==1&&gy==5&&s->world.party.champions[1].hp.current>45;
      if(chosen<0&&ok&&edge.resultCode==MOVE_OK&&edge.newMapIndex==3&&occupant<0&&(nearest>=2||measuredContact)&&!dm1prisoner_unsafe_resident_contact(s,nx,ny,NULL,NULL)){
       chosen=k;selected=edge;
      }
     }
     if(chosen<0)return 0;
     int accepted=M11_GameView_HandleInput(s,inputs[chosen]);
     fprintf(stderr,"PRISONER two-edge stage%d accepted%d T%u pose%d,%d HP%u/%u/%u poison%u/%u/%u\n",stage,accepted,s->world.gameTick,s->world.party.mapX,s->world.party.mapY,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.lifecycle.champions[0].poisonEventCount,s->world.lifecycle.champions[1].poisonEventCount,s->world.lifecycle.champions[2].poisonEventCount);
     if(accepted==M11_GAME_INPUT_IGNORED||s->world.party.mapX!=selected.newMapX||s->world.party.mapY!=selected.newMapY||!dm1iron_party_alive(s)||s->world.party.champions[0].hp.current<hp[0]||s->world.party.champions[1].hp.current<hp[1]||s->world.party.champions[2].hp.current<hp[2]||s->world.lifecycle.champions[1].poisonEventCount)return 0;
    }
    while(s->world.gameTick<=30385){
     int g36x=-1,g36y=-1,g37x=-1,g37y=-1;
     (void)locate_group(s,36,&g36x,&g36y,NULL);(void)locate_group(s,37,&g37x,&g37y,NULL);
     fprintf(stderr,"PRISONER two-edge reaction T%u pose%d,%d HP%u/%u/%u poison%u/%u/%u g36=%d,%d g37=%d,%d\n",s->world.gameTick,s->world.party.mapX,s->world.party.mapY,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.lifecycle.champions[0].poisonEventCount,s->world.lifecycle.champions[1].poisonEventCount,s->world.lifecycle.champions[2].poisonEventCount,g36x,g36y,g37x,g37y);
     if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||!dm1iron_party_alive(s)||s->world.party.champions[0].hp.current<hp[0]||s->world.party.champions[1].hp.current<hp[1]||s->world.party.champions[2].hp.current<hp[2]||s->world.lifecycle.champions[1].poisonEventCount)break;
    }
    int g36x=-1,g36y=-1,g37x=-1,g37y=-1;
    (void)locate_group(s,36,&g36x,&g36y,NULL);(void)locate_group(s,37,&g37x,&g37y,NULL);
    if(s->world.gameTick!=30386||!pose(s,3,4,6,0)||g36x!=0||g36y!=4||g37x!=1||g37y!=6||
       s->world.party.champions[0].hp.current<hp[0]||s->world.party.champions[1].hp.current<hp[1]||s->world.party.champions[2].hp.current<hp[2]||
       s->world.lifecycle.champions[0].poisonEventCount||s->world.lifecycle.champions[1].poisonEventCount||s->world.lifecycle.champions[2].poisonEventCount)return 0;
    {
     for(int stage=0;stage<2;stage++){
      for(int tick=0;tick<3&&s->dm1V1MovementPipeline.disabledMovementTicks;tick++)
       if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||!dm1iron_party_alive(s)||s->world.party.champions[0].hp.current<hp[0]||s->world.party.champions[1].hp.current<hp[1]||s->world.party.champions[2].hp.current<hp[2]||s->world.lifecycle.champions[1].poisonEventCount)return 0;
      struct PartyState_Compat predicted=s->world.party;
      struct MovementResult_Compat edge;memset(&edge,0,sizeof(edge));
      int projected=F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&predicted,MOVE_RIGHT,&edge);
      int nx=edge.newMapX,ny=edge.newMapY;
      int occupant=nx>=0&&ny>=0&&nx<32&&ny<32?dm1m3_group(s,nx,ny):-2;
      int nearest=nx>=0&&ny>=0&&nx<32&&ny<32?dm1wt_nearest(s,nx,ny):-1;
      fprintf(stderr,"PRISONER stair edge%d T%u from%d,%d projected%d code%d dest%d,%d occupant%d nearest%d gate%d HP%u/%u/%u\n",stage,s->world.gameTick,s->world.party.mapX,s->world.party.mapY,projected,edge.resultCode,nx,ny,occupant,nearest,s->dm1V1MovementPipeline.disabledMovementTicks,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
      if(!projected||edge.resultCode!=MOVE_OK||edge.newMapIndex!=3||nx!=5+stage||ny!=6||occupant>=0||nearest<2||dm1prisoner_unsafe_resident_contact(s,nx,ny,NULL,NULL)||s->dm1V1MovementPipeline.disabledMovementTicks)return 0;
      int accepted=M11_GameView_HandleInput(s,M12_MENU_INPUT_STRAFE_RIGHT);
      fprintf(stderr,"PRISONER stair step%d accepted%d T%u pose%d:%d,%d,d%d HP%u/%u/%u poison%u/%u/%u\n",stage,accepted,s->world.gameTick,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.lifecycle.champions[0].poisonEventCount,s->world.lifecycle.champions[1].poisonEventCount,s->world.lifecycle.champions[2].poisonEventCount);
      if(accepted==M11_GAME_INPUT_IGNORED||s->world.party.mapIndex!=3||s->world.party.mapX!=nx||s->world.party.mapY!=ny||s->world.party.champions[0].hp.current<hp[0]||s->world.party.champions[1].hp.current<hp[1]||s->world.party.champions[2].hp.current<hp[2]||s->world.lifecycle.champions[1].poisonEventCount)return 0;
     }
     int turned=M11_GameView_HandleInput(s,M12_MENU_INPUT_TURN_RIGHT);
     fprintf(stderr,"PRISONER stair turn%d T%u pose%d:%d,%d,d%d HP%u/%u/%u\n",turned,s->world.gameTick,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
     if(turned==M11_GAME_INPUT_IGNORED||!pose(s,3,6,6,1))return 0;
     return 1;
    }
   }
   dm1p_frontier(s,6,6,1);
   return 0;
  }
  if(tailVisits[x][y]<255)tailVisits[x][y]++;
  fprintf(stderr,"PRISONER south actual blocked stair decision%d attempt%d party%d,%d nearest%d HP%u/%u/%u T%u\n",
   decision,blockedAttempts+1,x,y,nearest,s->world.party.champions[0].hp.current,
   s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.gameTick);
  /* The shared frontier/combat controller admits actual source-open floor
   * cells, including the opened trick wall, after every AI phase. */
  if(++blockedAttempts>32||!dm1prisoner_blocked_waypoint_edge(s,fb,6,6,1,tailVisits,blockedAttempts)||
     !dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s)){
   dm1p_frontier(s,6,6,1);return 0;
  }
 }

 return pose(s,3,6,6,1);
}

#endif
