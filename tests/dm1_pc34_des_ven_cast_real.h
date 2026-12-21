/* Actual-input Lo Des Ven, verified through a closed native grate. MENU G0487[12]/Water19, paid11 mana,
 * independent F0412 XP/practice validation, F0327 launch and native FF86
 * C14/C49/C11 owners. No engine state or RNG is installed. */
#ifndef DM1_PC34_DES_VEN_CAST_REAL_H
#define DM1_PC34_DES_VEN_CAST_REAL_H
#include "dm1_v1_spell_casting_pc34_compat.h"
#define DES_VEN_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Des Ven: %s tick%u\n",m,s->world.gameTick);return 0;}}while(0)
static int dm1des_ven_last_cast_created;
static int dm1des_ven_last_cast_projectile=-1;
static int dm1des_ven_event_rows(const M11_GameViewState *s)
{
 return F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline)?
  F0720c_TIMELINE_GetCapacity_Compat(&s->world.timeline):s->world.timeline.count;
}
static int dm1des_ven_event_at(const M11_GameViewState *s,int slot,struct TimelineEvent_Compat *out)
{
 if(F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline)){
  struct DM1_Event_V1 source;
  return F0731_TIMELINE_NativeSlotLookup_Compat(&s->world.timeline,slot,&source,out);
 }
 *out=s->world.timeline.events[slot];return 1;
}
static int dm1des_ven_cast_for_caster(M11_GameViewState *s,unsigned char *fb,int caster)
{
    dm1des_ven_last_cast_created=0;dm1des_ven_last_cast_projectile=-1;
    DES_VEN_REQUIRE(caster>=0&&caster<3&&s->world.party.champions[caster].present,"real Des Ven caster is an actual present party champion");
    DES_VEN_REQUIRE(s->world.party.champions[caster].mana.current>=11&&!s->actionDisabledTicks[caster],"actual caster has paid-rune mana and no live action gate");
    if(!s->spellPanelOpen)DES_VEN_REQUIRE(dm1heal_click(s,fb,319,74),"open actual rune panel for a real Des Ven");
    if(s->dm1SpellCasting.magicCasterIndex!=caster)
        DES_VEN_REQUIRE(dm1heal_click(s,fb,caster==0?235:caster==1?(s->dm1SpellCasting.magicCasterIndex==0?281:248):295,43)&&
            s->dm1SpellCasting.magicCasterIndex==caster,"select the actual champion through F0393's genuinely rendered caster tab");
    unsigned mana=s->world.party.champions[caster].mana.current;
    uint32_t castBefore=0;int level=M11_GameView_GetSkillLevel(s,caster,19),beforeActive=0;
    DES_VEN_REQUIRE(s->world.things&&s->world.things->projectiles&&s->world.things->rawThingData[THING_TYPE_PROJECTILE],"genuine loaded native C14 pool is available");
    int nativeFree=-1,runtimeFree=-1;
    for(int i=0;i<s->world.things->projectileCount&&nativeFree<0;i++)
        if(dm1topaz_word(s->world.things->rawThingData[THING_TYPE_PROJECTILE]+i*8)==THING_NONE)nativeFree=i;
    for(int i=0;i<PROJECTILE_LIST_CAPACITY;i++) {
        beforeActive+=s->world.projectiles.entries[i].reserved3!=0;
        if(runtimeFree<0&&!s->world.projectiles.entries[i].reserved3)runtimeFree=i;
    }
    DES_VEN_REQUIRE(nativeFree>=0&&nativeFree==runtimeFree,"actual native/runtime first-free C14 allocation agrees before paid runes");
    DES_VEN_REQUIRE(s->spellBuffer.runeCount==0&&dm1heal_click(s,fb,236,52)&&
        s->world.party.champions[caster].mana.current==mana-1&&dm1heal_click(s,fb,292,52)&&
        s->world.party.champions[caster].mana.current==mana-7&&dm1heal_click(s,fb,236,52)&&
        s->world.party.champions[caster].mana.current==mana-11,
        "ordinary Lo Des Ven rune UI pays exact1/6/4 mana before source Water19 validation");
    /* The real cast click redraws first. Clone only AFTER that exact draw:
     * MENU.C F0412:1826 consumes RANDOM8 XP before1834-1841 practice RNG. */
    M11_GameView_Draw(s,fb,320,200);
    struct RngState_Compat validationRng=s->world.masterRng;
    struct SpellDefinition_Compat spell;struct SpellCastRequest_Compat request;
    int spellIndex=-1,failure=-1;unsigned int packed=0;
    DES_VEN_REQUIRE(F0750_MAGIC_EncodeRuneSequence_Compat(&s->spellBuffer,&packed)&&packed==0x606a6c00u&&
        F0752_MAGIC_LookupSpellInTable_Compat(packed,&spellIndex,&spell)&&spell.skillIndex==19&&
        spellIndex==12&&spell.baseRequiredSkillLevel==1&&spell.kind==2,
        "actual encoded LoDesVen selects the original Water19 projectile spell with source requirement2");
    memset(&request,0,sizeof(request));
    const struct ChampionState_Compat *champ=&s->world.party.champions[caster];
    request.championIndex=caster;request.currentMana=champ->mana.current;request.maximumMana=champ->mana.maximum;
    request.skillLevelForSpell=M11_GameView_GetSkillLevel(s,caster,spell.skillIndex);
    request.statisticWisdom=champ->attributes[CHAMPION_ATTR_WISDOM];request.luckCurrent=s->world.magic.luckCurrent;
    request.partyDirection=s->world.party.direction;request.partyMapIndex=s->world.party.mapIndex;
    request.partyMapX=s->world.party.mapX;request.partyMapY=s->world.party.mapY;
    request.gameTimeTicksLow=(int)(s->world.gameTick&0x7fffffffu);request.spellTableIndex=spellIndex;request.rawSymbolsPacked=(int)packed;
    for(int hand=0;hand<2;hand++) {
        unsigned short t=champ->inventory[hand?CHAMPION_SLOT_HAND_LEFT:CHAMPION_SLOT_ACTION_HAND];
        if(t!=THING_NONE&&THING_GET_TYPE(t)==THING_TYPE_POTION&&s->world.things->potions[THING_GET_INDEX(t)].type==20)request.hasEmptyFlaskInHand=1;
    }
    int xpDraw=F0732_COMBAT_RngRandom_Compat(&validationRng,8);
    int accepted=F0754_MAGIC_ValidatePaidCastRequest_Compat(&request,&spell,1,&validationRng,&failure);
    fprintf(stderr,"source F0412 cloned validation Water%d wisdom%d XPdraw%d accepted%d failure%d actualTick%u\n",request.skillLevelForSpell,request.statisticWisdom,xpDraw,accepted,failure,s->world.gameTick);
    struct ChampionLifecycleState_Compat predictedLife=s->world.lifecycle.champions[caster];
    {
        int beforeLevel,afterLevel;
        int xp=accepted?xpDraw+36:(xpDraw+36)>>(2-request.skillLevelForSpell);
        (void)F0849_LIFECYCLE_AddSkillExperienceWithPolicy_Compat(&predictedLife,19,xp,
            s->world.dungeon->maps[s->world.party.mapIndex].difficulty,s->world.gameTick,
            s->world.lifecycle.lastCreatureAttackTime,&beforeLevel,&afterLevel,s->world.skillAccumulatorPolicy);
    }
    /* CHAMPION.C F0327:2098-2104 adjusts weak spell launches before F0326. */
    int sourceLaunchKE=dm1_spell_projectileKineticEnergy(1,request.skillLevelForSpell,6);
    int sourceLaunchStep=dm1_spell_projectileStepEnergy(request.maximumMana);
    if(sourceLaunchKE<(sourceLaunchStep<<2)){sourceLaunchKE+=3;--sourceLaunchStep;}
    castBefore=s->world.gameTick;
    DES_VEN_REQUIRE(M11_GameView_HandlePointerButton(s,250,68,M11_DM1_MOUSE_MASK_LEFT)!=M11_GAME_INPUT_IGNORED,
        "dispatch CAST immediately after the validated Draw without another RNG-consuming redraw");
    (void)M11_GameView_HandlePointerButtonRelease(s,250,68,M11_DM1_MOUSE_MASK_LEFT);
    if(!accepted) {
        int activeAfter=0;for(int i=0;i<PROJECTILE_LIST_CAPACITY;i++)activeAfter+=s->world.projectiles.entries[i].reserved3!=0;
        DES_VEN_REQUIRE(s->world.party.champions[caster].mana.current==mana-11&&
            memcmp(s->world.lifecycle.champions[caster].skills20,predictedLife.skills20,sizeof(predictedLife.skills20))==0&&
            s->spellBuffer.runeCount==0&&activeAfter==beforeActive&&s->world.gameTick==castBefore,
            "source-predicted real practice failure keeps paid mana, exact F0412 XP and no new Des Ven");
        return 1;
    }
    int active=0,magic=0;
    for(int i=0;i<PROJECTILE_LIST_CAPACITY;i++)if(s->world.projectiles.entries[i].reserved3) {
        active++;
        DES_VEN_REQUIRE(i<s->world.things->projectileCount,"active projectile has a bounded genuine native pool slot");
        const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_PROJECTILE]+i*8;
        fprintf(stderr,"actual rune C14 slot%d subtype%d runtimeThing%04x rawNext%04x rawSlot%04x event%u typedSlot%04x\n",i,s->world.projectiles.entries[i].projectileSubtype,(unsigned short)s->world.projectiles.entries[i].reserved1,dm1topaz_word(raw),dm1topaz_word(raw+2),dm1topaz_word(raw+6),s->world.things->projectiles[i].slot);
        if(i==nativeFree) {
            struct TimelineEvent_Compat nativeEvent;
            int eventValid=dm1topaz_word(raw+6)<dm1des_ven_event_rows(s)&&
                dm1des_ven_event_at(s,dm1topaz_word(raw+6),&nativeEvent);
            DES_VEN_REQUIRE(dm1topaz_word(raw)!=THING_NONE&&
                dm1topaz_word(raw)==s->world.things->projectiles[i].next&&
                dm1topaz_word(raw+2)==0xff86&&dm1topaz_word(raw+6)==s->world.things->projectiles[i].eventIndex&&
                s->world.things->projectiles[i].slot==0xff86&&
                s->world.projectiles.entries[i].projectileSubtype==PROJECTILE_SUBTYPE_POISON_BOLT&&
                s->world.projectiles.entries[i].kineticEnergy==sourceLaunchKE&&
                raw[4]==s->world.projectiles.entries[i].kineticEnergy&&
                s->world.things->projectiles[i].kineticEnergy==raw[4]&&
                raw[5]==s->world.things->projectiles[i].attack&&
                s->world.projectiles.entries[i].attack==raw[5]&&
                s->world.projectiles.entries[i].stepEnergy==sourceLaunchStep&&
                key_owner_count(s,(unsigned short)(0x3800|i))==1&&
                eventValid&&nativeEvent.kind==TIMELINE_EVENT_PROJECTILE_MOVE&&
                nativeEvent.aux0==i&&nativeEvent.fireAtTick==castBefore+1,
                "real successful rune Des Ven retains native raw/typed FF86 C14 event ownership");
            dm1des_ven_last_cast_projectile=i;
            magic++;
        }
    }
    fprintf(stderr,"actual LoDesVen caster%d Water%d mana%u->%u active%d->%d FF86%d tick%u\n",caster,level,mana,s->world.party.champions[caster].mana.current,beforeActive,active,magic,s->world.gameTick);
    /* F0331 decays temporary experience on scheduled needs ticks. */
    int needsPasses=DM1_V1_Needs_TimeEffectsPassCountForSource(
        castBefore+1,0,DM1_NEEDS_EDITION_LATER);
    while(needsPasses-->0)
        (void)F0847_LIFECYCLE_ApplyTemporaryXPDecay_Compat(&predictedLife);
    DES_VEN_REQUIRE(s->world.party.champions[caster].mana.current>=mana-11&&
        s->world.party.champions[caster].mana.current<=mana-9&&
        magic==1&&s->world.gameTick==castBefore+1&&s->spellBuffer.runeCount==0&&
        memcmp(s->world.lifecycle.champions[caster].skills20,predictedLife.skills20,sizeof(predictedLife.skills20))==0,
        "accepted source-cloned F0412 cast advances one real tick, clears runes and publishes exactly one native FF86 projectile");
    int c11=0;
    for(int i=0;i<dm1des_ven_event_rows(s);i++) {
        struct TimelineEvent_Compat e;if(!dm1des_ven_event_at(s,i,&e))continue;
        if(e.kind==TIMELINE_EVENT_ENABLE_CHAMPION_ACTION&&e.aux4==caster) {
            DES_VEN_REQUIRE(e.fireAtTick==castBefore+16&&e.aux0==DM1_EVENT_ENABLE_CHAMPION_ACTION&&
                e.aux2==DM1_EVENT_ENABLE_CHAMPION_ACTION,"accepted Des Ven owns native C11 at commandT+16");++c11;
        }
    }
    DES_VEN_REQUIRE(c11==1&&s->actionDisabledTicks[caster]==15,"public post-END projection preserves native16-tick deadline at T+1");
    dm1des_ven_last_cast_created=1;
    return 1;
}

#undef DES_VEN_REQUIRE
#endif
