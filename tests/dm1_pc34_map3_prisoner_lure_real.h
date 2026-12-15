/* Actual sight contact, bounded lure and receipt-proven Katana escape. No
 * creature pose, target, HP, RNG or timer is installed by this controller.
 * The six loop cells and northern corridors are original map3 floors. */
#ifndef DM1_PC34_MAP3_PRISONER_LURE_REAL_H
#define DM1_PC34_MAP3_PRISONER_LURE_REAL_H
#include <limits.h>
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
 fprintf(stderr,"PRISONER antivenin resources caster2 mana%u healing%d flaskSlot%d type%d flask%04x owners%d cursor%04x T%u\n",
  mana,skill,slot,s->world.things->potions[21].type,flask,slot>=0?dm1cavern_owners(s,flask):-1,
  DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s),s->world.gameTick);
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


/* Historical transport proof stays all-alive. After that checkpoint only
 * actual melee receipts can advance this controller-owned lifetime ledger. */
static const int dm1prisoner_residents[4]={33,34,36,37};
static struct { unsigned short hp[4];int count,deaths;unsigned short possessions[64];int possessionCount; } dm1prisoner_ledger[4];
static int dm1prisoner_ledger_active;
static int dm1prisoner_vi_prepared,dm1prisoner_vi_drunk;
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
 dm1p_frontier(s,4,3,1);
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
 if(!pose(s,3,0,3,1)||!dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s))return 0;
 for(int step=0;step<4;step++){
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
 }
 return pose(s,3,4,3,1);
}
static int dm1prisoner_vi_phase(M11_GameViewState *s,int accepted,uint64_t cursor)
{
 int receipts=dm1prisoner_tail_events(s,cursor);
 int nearest=dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY);
 fprintf(stderr,"PRISONER finite Vi actual phase result%d nearest%d cooldown%u HP%u/%u/%u T%u\n",
  accepted,nearest,s->actionDisabledTicks[1],s->world.party.champions[0].hp.current,
  s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.gameTick);
 return accepted&&receipts&&pose(s,3,4,3,1)&&nearest>=4&&
  dm1cavern_owners(s,0x2015)==1&&dm1cavern_owners(s,dm1g3_original_katana)==1&&
  dm1wt_poison(s)&&dm1prisoner_resident_lifetimes(s);
}
#define PRISONER_VI_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"PRISONER finite Vi gap: %s T%u\n",m,s->world.gameTick);return 0;}}while(0)
#define PRISONER_VI_STEP(call) (phaseCursor=s->world.dm1RuntimeEventSequence,dm1prisoner_vi_phase(s,(call),phaseCursor))
/* Same real inventory/rune/caster/restore sequence as cavern brew_ready_vi,
 * with a safety/receipt/owner observation after each UI operation. */
static int dm1prisoner_brew_one_vi(M11_GameViewState *s,unsigned char *fb)
{
    uint64_t phaseCursor;
    dm1prisoner_vi_initial_diagnostic(s,"at chosen4,3,E before brew guard");
    PRISONER_VI_REQUIRE(!dm1prisoner_vi_prepared&&!dm1prisoner_vi_drunk&&pose(s,3,4,3,1)&&
        dm1wt_nearest(s,4,3)>=4&&dm1wt_poison(s)&&dm1prisoner_resident_lifetimes(s)&&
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
   if(nx<0||ny<0||nx>=32||ny>=32||dm1m3_group(s,nx,ny)>=0)continue;
   int element=dm1m3_square(s,nx,ny)>>5;
   if(element!=DUNGEON_ELEMENT_CORRIDOR&&element!=DUNGEON_ELEMENT_DOOR)continue;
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
  if(distance>1){
   M12_MenuInput toward;int nx=-1,ny=-1;
   if(dm1prisoner_adjacent_path(s,gi,&toward,&nx,&ny)){
    uint64_t cursor=s->world.dm1RuntimeEventSequence;uint32_t tick=s->world.gameTick;
    int moved=M11_GameView_HandleInput(s,toward);int receipts=dm1prisoner_tail_events(s,cursor);
    dm1prisoner_combat_diagnostic(s,gi,decision,retreat,"actual BFS approach",moved,nx,ny);
    if(!receipts||moved==M11_GAME_INPUT_IGNORED||s->world.gameTick!=tick+1||
       s->world.party.mapX!=nx||s->world.party.mapY!=ny||!dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s))
     PRISONER_COMBAT_FAIL("BFS approach input/pose/ledger");
    continue;
   }
  }
  int ready=!s->actionDisabledTicks[1]&&s->world.party.champions[1].stamina.current>=s->world.party.champions[1].stamina.maximum/8;
  /* CHAMPION.C F0331:2362-2412 recovers source stamina through real
   * time/food/water; moving every decision spends the recovery again.
   * Current separation is an observation, never a promise of AI safety. */
  int recoveryNearest=dm1wt_nearest(s,px,py);
  if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")&&!s->resting&&
     !s->world.partyIsResting&&!s->world.lifecycle.rest.isResting&&
     s->world.party.champions[1].stamina.current<s->world.party.champions[1].stamina.maximum/8&&
     distance>=2&&recoveryNearest>=2) {
   /* GAMELOOP.C:130-138 MEDIA240 includes I34E: awake F0331 is due
    * on GameTime&63==0. This declared phase consumes one controller
    * decision, never resets noProgress, and counts every actual idle.
    * CHAMPION.C F0331:2362-2412 pays recovery from finite food/water. */
   unsigned stamina=s->world.party.champions[1].stamina.current;
   unsigned cap=64u-(s->world.gameTick&63u),elapsed=0;
   int adjacent=0;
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
   if(elapsed==cap&&s->world.party.champions[1].stamina.current<=stamina)
    PRISONER_COMBAT_FAIL("normal due F0331 pulse gave no actual stamina gain");
   if(dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY)<2)adjacent=1;
   fprintf(stderr,"PRISONER normal recovery phase end decision%d elapsed%u cap%u adjacent%d stamina%u->%u nonprogress%u T%u\n",
    decision,elapsed,cap,adjacent,stamina,s->world.party.champions[1].stamina.current,noProgress,s->world.gameTick);
   retreat=adjacent?1:0;
   continue; /* Requery actual threats/paths; adjacent resumes ordinary retreat. */
  }
  if(!ready&&distance>=2&&recoveryNearest>=2) {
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
   retreat=1;continue;
  }
  static const int moves[4]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT};
  static const M12_MenuInput inputs[4]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT};
  int best=-1,scoreBest=-100000,bestRange=distance,riskBest=-1,riskScore=-100000,riskRange=0;
  struct MovementResult_Compat chosen,riskChosen;
  for(int k=0;k<4;k++){
   struct PartyState_Compat projected=s->world.party;struct MovementResult_Compat edge;
   if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&projected,moves[k],&edge)||edge.resultCode!=MOVE_OK||edge.newMapIndex!=3)continue;
   int x=edge.newMapX,y=edge.newMapY;
   if(x<0||y<0||x>=32||y>=32||dm1m3_group(s,x,y)>=0)continue;
   unsigned square=dm1m3_square(s,x,y);int element=square>>5;
   if(element!=DUNGEON_ELEMENT_CORRIDOR&&element!=DUNGEON_ELEMENT_DOOR)continue;
   int otherNearest=64;
   for(int group=0;group<s->world.things->groupCount;group++)if(group!=gi&&s->world.things->groups[group].health[0]){
    int ox,oy;if(locate_group(s,group,&ox,&oy,NULL)==3){int range=abs(ox-x)+abs(oy-y);if(range<otherNearest)otherNearest=range;}
   }
   int range=abs(gx-x)+abs(gy-y),approach=ready&&!retreat;
   fprintf(stderr,"PRISONER combat candidate decision%d input%d destination%d,%d element%d doorState%d targetRange%d otherNearest%d approach%d visits%d T%u\n",decision,inputs[k],x,y,element,square&7,range,otherNearest,approach,visits[x][y],s->world.gameTick);
   int score=-abs(range-(approach?1:2))*32-abs(6-x)-abs(6-y)-(visits[x][y]>12?12:visits[x][y])*8;
   if(otherNearest==1&&range>=2){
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
     unsigned tile=dm1m3_square(s,nx,ny);int kind=tile>>5;
     if((kind==DUNGEON_ELEMENT_CORRIDOR||kind==DUNGEON_ELEMENT_DOOR)&&dm1wt_nearest(s,nx,ny)>=2)outlets++;
    }
    int riskCost=score+outlets*64;
    if(x==preparedX&&y==preparedY)riskCost+=1000;
    if(riskCost>riskScore){riskScore=riskCost;riskBest=k;riskChosen=edge;riskRange=range;}
   }
   if(otherNearest<2||range<(approach?1:2))continue;
   if(x==preparedX&&y==preparedY&&range==1)score+=1000;
   if(score>scoreBest){scoreBest=score;best=k;chosen=edge;bestRange=range;}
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
   int moved=M11_GameView_HandleInput(s,inputs[best]);
   int receipts=dm1prisoner_tail_events(s,cursor);
   dm1prisoner_combat_diagnostic(s,gi,decision,retreat,"actual movement",moved,chosen.newMapX,chosen.newMapY);
   if(!receipts||moved==M11_GAME_INPUT_IGNORED||s->world.party.mapX!=chosen.newMapX||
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
   if(s->world.things->groups[gi].behavior==DM1_BEHAVIOR_ATTACK||s->world.things->groups[gi].behavior==DM1_BEHAVIOR_APPROACH){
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
  for(int n=0;n<4;n++){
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
    if(element!=DUNGEON_ELEMENT_CORRIDOR&&element!=DUNGEON_ELEMENT_DOOR)continue;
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
    if(element!=DUNGEON_ELEMENT_CORRIDOR&&element!=DUNGEON_ELEMENT_DOOR)continue;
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
  if(occupant>=0||(element!=DUNGEON_ELEMENT_CORRIDOR&&
     element!=DUNGEON_ELEMENT_DOOR))continue;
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
 if(s->world.lifecycle.champions[1].poisonEventCount && !dm1prisoner_prepare_antivenin(s,fb))return 0;
 if(!dm1prisoner_contact(s,fb)){fprintf(stderr,"PRISONER east failure contact GT%u pose%d,%d HP%u/%u/%u\n",s->world.gameTick,s->world.party.mapX,s->world.party.mapY,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 0;}
 if(s->world.things->potions[21].type==10&&!dm1prisoner_drink_antivenin(s,fb,1))return 0;
 int tailAntiveninDoses=0;
 if(!dm1prisoner_lure_walk(s,fb,0,3,1)){fprintf(stderr,"PRISONER east failure first lure GT%u pose%d,%d HP%u/%u/%u\n",s->world.gameTick,s->world.party.mapX,s->world.party.mapY,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 0;}
 if(pose(s,3,6,6,1))return 1;
 if(!dm1prisoner_vi_checkpoint(s)||!dm1prisoner_brew_one_vi(s,fb))return 0;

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
  if(tailVisits[x][y]<255)tailVisits[x][y]++;
  fprintf(stderr,"PRISONER south actual blocked stair decision%d attempt%d party%d,%d nearest%d HP%u/%u/%u T%u\n",
   decision,blockedAttempts+1,x,y,nearest,s->world.party.champions[0].hp.current,
   s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.gameTick);
  /* The shared frontier/combat controller admits only actual free source
   * corridors/doors, retaining the original closed shortcut fakewall. */
  if(++blockedAttempts>32||!dm1prisoner_blocked_waypoint_edge(s,fb,6,6,1,tailVisits,blockedAttempts)||
     !dm1wt_poison(s)||!dm1prisoner_resident_lifetimes(s)){
   dm1p_frontier(s,6,6,1);return 0;
  }
 }

 return pose(s,3,6,6,1);
}

#endif
