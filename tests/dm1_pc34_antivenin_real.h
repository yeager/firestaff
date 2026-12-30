/* Native Lo Vi Bro brewing and F0323 mouth input. Include after dm1wt_poison. */
#ifndef DM1_PC34_ANTIVENIN_REAL_H
#define DM1_PC34_ANTIVENIN_REAL_H
#define ANTIVENIN_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Prisoner antivenin: %s T%u\n",m,s->world.gameTick);return 0;}}while(0)
/* MENU.C:44-49,72 / F0399 / F0411-F0412: Lo Vi Bro costs1+3+7,
 * creates type10 in the caster's real flask, and retains paid source time. */
static int dm1prisoner_prepare_potion(M11_GameViewState *s,unsigned char *fb,int healing)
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
 ANTIVENIN_REQUIRE(slot>=0&&s->world.things->potions[21].type==20&&mana>=(healing?4u:11u)&&skill>=2&&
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
  s->world.party.champions[2].mana.current==mana-4&&(healing||dm1heal_click(s,fb,292,52))&&
  s->world.party.champions[2].mana.current==mana-(healing?4u:11u)&&dm1heal_click(s,fb,250,68)&&
  s->spellBuffer.runeCount==0&&s->world.things->potions[21].type==(healing?14:10)&&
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
 fprintf(stderr,"actual %s caster2 mana%u->%u power%u T%u\n",healing?"Lo Vi":"Lo Vi Bro",mana,s->world.party.champions[2].mana.current,s->world.things->potions[21].power,s->world.gameTick);
 return 1;
}
static int dm1prisoner_prepare_antivenin(M11_GameViewState *s,unsigned char *fb)
{ return dm1prisoner_prepare_potion(s,fb,0); }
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
 for(int h=0;h<3;h++)ANTIVENIN_REQUIRE((s->world.party.champions[h].hp.current==hp[h]||
  /* F0349 caps the drinker's health at the maximum, which matters only when
   * the test aid has raised it above that. */
  (h==recipient&&hp[h]>s->world.party.champions[h].hp.maximum&&
   s->world.party.champions[h].hp.current==s->world.party.champions[h].hp.maximum))&&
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
#endif
