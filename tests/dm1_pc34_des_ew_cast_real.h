#include "dm1_v1_champion_needs_pc34_compat.h"
/* Source-derived Lo Des Ew UI path, executed against original PC34
 * Water Elemental150 in the Level 11 main-exit campaign. The Teowand
 * route bypasses Ghost32 alive; that separate Ghost branch remains open.
 * MENU.C F0412 table11/Earth18 and
 * CHAMPION.C F0327 native FF83. No world/RNG/pose/stat injection.
 * Include after the campaign's existing UI, owner and source helpers. */
#ifndef DM1_PC34_DES_EW_CAST_REAL_H
#define DM1_PC34_DES_EW_CAST_REAL_H
#include "dm1_v1_spell_casting_pc34_compat.h"
#define DES_EW_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Des Ew: %s tick%u\n",m,s->world.gameTick);return 0;}}while(0)
static int dm1des_ew_last_cast_created;
static int dm1des_ew_last_cast_projectile=-1;
/* GROUP.C F0207:1691 updates G0361 before PROJEXPL.C F0230:1305-1414.
 * DEFS.H:1658 defines M058; CHAMPION.C F0304:865-989 owns XP scaling.
 * These award source CREATURE_INFO M058 experience to PARRY7/FIGHTER0 before
 * damage, including misses. A live cast tick can therefore change skills
 * beyond Earth/Wizard. Reconcile only receipt-owned attacks, validate each
 * raw award against the original creature table and keep the full XP check. */
static int dm1des_ew_predict_concurrent_parry_xp(
    M11_GameViewState *s, int caster, uint64_t cursor,
    struct ChampionLifecycleState_Compat *predictedLife)
{
    DM1RuntimeEventReceipt_Compat receipts[DM1_RUNTIME_EVENT_RECEIPT_CAPACITY];
    unsigned char matched[TICK_EMISSION_CAPACITY] = {0};
    uint64_t dropped = 0;
    int awards = 0;
    size_t count = DM1_RuntimeEventReceiptsSince_Compat(&s->world, &cursor,
        receipts, DM1_RUNTIME_EVENT_RECEIPT_CAPACITY, &dropped);
    DES_EW_REQUIRE(!dropped && cursor == s->world.dm1RuntimeEventSequence &&
            s->lastTickResult.emissionCount >= 0 &&
            s->lastTickResult.emissionCount <= TICK_EMISSION_CAPACITY,
        "the cast tick's native attack and XP observations remain complete");
    for (size_t i = 0; i < count; ++i) {
        const DM1RuntimeEventReceipt_Compat *attack = &receipts[i];
        struct DM1CreatureInfo_Compat info;
        if (attack->kind != DM1_RUNTIME_EVENT_CREATURE_ATTACK ||
            attack->championIndex != caster) continue;
        DES_EW_REQUIRE(attack->mapIndex >= 0 &&
                attack->mapIndex < s->world.dungeon->header.mapCount &&
                F0890d_ORCH_GetCreatureInfoForWorld_Compat(&s->world,
                    attack->creatureType, &info),
            "a concurrent native attack retains its original creature XP context");
        int experience = (info.properties >> 8) & 15;
        if (!experience) continue;
        int emission = -1;
        for (int e = 0; e < s->lastTickResult.emissionCount; ++e) {
            const struct TickEmission_Compat *award = &s->lastTickResult.emissions[e];
            if (!matched[e] && award->kind == EMIT_XP_AWARD &&
                award->payload[0] == caster && award->payload[1] == LIFECYCLE_SKILL_PARRY &&
                award->payload[2] == experience) {
                emission = e;
                break;
            }
        }
        DES_EW_REQUIRE(emission >= 0,
            "each source F0230 attack owns one exact M058 Parry XP award");
        matched[emission] = 1;
        int beforeLevel = 0, afterLevel = 0;
        (void)F0849_LIFECYCLE_AddSkillExperienceWithPolicy_Compat(predictedLife,
            LIFECYCLE_SKILL_PARRY, experience,
            s->world.dungeon->maps[attack->mapIndex].difficulty, attack->gameTick,
            s->world.lifecycle.lastCreatureAttackTime, &beforeLevel, &afterLevel,
            s->world.skillAccumulatorPolicy);
        ++awards;
    }
    for (int e = 0; e < s->lastTickResult.emissionCount; ++e) {
        const struct TickEmission_Compat *award = &s->lastTickResult.emissions[e];
        DES_EW_REQUIRE(award->kind != EMIT_XP_AWARD || award->payload[0] != caster ||
                award->payload[1] != LIFECYCLE_SKILL_PARRY || matched[e],
            "no unrelated Parry award can bypass the exact spell/defense XP prediction");
    }
    if (awards)
        fprintf(stderr, "Des Ew concurrent native Parry awards%d caster%d tick%u\n",
            awards, caster, s->world.gameTick);
    return 1;
}
static int dm1des_ew_cast_for_caster(M11_GameViewState *s,unsigned char *fb,int caster)
{
    dm1des_ew_last_cast_created=0;dm1des_ew_last_cast_projectile=-1;
    DES_EW_REQUIRE(caster>=0&&caster<3&&s->world.party.champions[caster].present,"real Des Ew caster is an actual present party champion");
    DES_EW_REQUIRE(s->world.party.champions[caster].mana.current>=12&&!s->actionDisabledTicks[caster],"actual caster has paid-rune mana and no live action gate");
    if(!s->spellPanelOpen)DES_EW_REQUIRE(dm1heal_click(s,fb,319,74),"open actual rune panel for a real Des Ew");
    if(s->dm1SpellCasting.magicCasterIndex!=caster)
        DES_EW_REQUIRE(dm1heal_click(s,fb,caster==0?235:caster==1?(s->dm1SpellCasting.magicCasterIndex==0?281:248):295,43)&&
            s->dm1SpellCasting.magicCasterIndex==caster,"select the actual champion through F0393's genuinely rendered caster tab");
    unsigned mana=s->world.party.champions[caster].mana.current;
    uint32_t castBefore=0;int level=M11_GameView_GetSkillLevel(s,caster,18),beforeActive=0;
    DES_EW_REQUIRE(s->world.things&&s->world.things->projectiles&&s->world.things->rawThingData[THING_TYPE_PROJECTILE],"genuine loaded native C14 pool is available");
    int nativeFree=-1,runtimeFree=-1;
    for(int i=0;i<s->world.things->projectileCount&&nativeFree<0;i++)
        if(dm1topaz_word(s->world.things->rawThingData[THING_TYPE_PROJECTILE]+i*8)==THING_NONE)nativeFree=i;
    for(int i=0;i<PROJECTILE_LIST_CAPACITY;i++) {
        beforeActive+=s->world.projectiles.entries[i].reserved3!=0;
        if(runtimeFree<0&&!s->world.projectiles.entries[i].reserved3)runtimeFree=i;
    }
    DES_EW_REQUIRE(nativeFree>=0&&nativeFree==runtimeFree,"actual native/runtime first-free C14 allocation agrees before paid runes");
    DES_EW_REQUIRE(s->spellBuffer.runeCount==0&&dm1heal_click(s,fb,236,52)&&
        s->world.party.champions[caster].mana.current==mana-1&&dm1heal_click(s,fb,292,52)&&
        s->world.party.champions[caster].mana.current==mana-7&&dm1heal_click(s,fb,250,52)&&
        s->world.party.champions[caster].mana.current==mana-12,
        "ordinary Lo Des Ew rune UI pays exact1/6/5 mana before source Earth18 validation");
    /* The real cast click redraws first. Clone only AFTER that exact draw:
     * MENU.C F0412:1826 consumes RANDOM8 XP before1834-1841 practice RNG. */
    M11_GameView_Draw(s,fb,320,200);
    struct RngState_Compat validationRng=s->world.masterRng;
    struct SpellDefinition_Compat spell;struct SpellCastRequest_Compat request;
    int spellIndex=-1,failure=-1;unsigned int packed=0;
    DES_EW_REQUIRE(F0750_MAGIC_EncodeRuneSequence_Compat(&s->spellBuffer,&packed)&&packed==0x606a6d00u&&
        F0752_MAGIC_LookupSpellInTable_Compat(packed,&spellIndex,&spell)&&spell.skillIndex==18&&
        spellIndex==11&&spell.baseRequiredSkillLevel==1&&spell.kind==2,
        "actual encoded LoDesEw selects the original Earth18 projectile spell with source requirement2");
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
    fprintf(stderr,"source F0412 cloned validation Earth%d wisdom%d XPdraw%d accepted%d failure%d actualTick%u\n",request.skillLevelForSpell,request.statisticWisdom,xpDraw,accepted,failure,s->world.gameTick);
    struct ChampionLifecycleState_Compat predictedLife=s->world.lifecycle.champions[caster];
    {
        int beforeLevel,afterLevel;
        int xp=accepted?xpDraw+36:(xpDraw+36)>>(2-request.skillLevelForSpell);
        (void)F0849_LIFECYCLE_AddSkillExperienceWithPolicy_Compat(&predictedLife,18,xp,
            s->world.dungeon->maps[s->world.party.mapIndex].difficulty,s->world.gameTick,
            s->world.lifecycle.lastCreatureAttackTime,&beforeLevel,&afterLevel,s->world.skillAccumulatorPolicy);
    }
    /* CHAMPION.C F0327:2098-2104 adjusts weak spell launches before F0326. */
    int sourceLaunchKE=dm1_spell_projectileKineticEnergy(1,request.skillLevelForSpell,3);
    int sourceLaunchStep=dm1_spell_projectileStepEnergy(request.maximumMana);
    if(sourceLaunchKE<(sourceLaunchStep<<2)){sourceLaunchKE+=3;--sourceLaunchStep;}
    castBefore=s->world.gameTick;
    uint64_t castReceiptCursor=s->world.dm1RuntimeEventSequence;
    DES_EW_REQUIRE(M11_GameView_HandlePointerButton(s,250,68,M11_DM1_MOUSE_MASK_LEFT)!=M11_GAME_INPUT_IGNORED,
        "dispatch CAST immediately after the validated Draw without another RNG-consuming redraw");
    (void)M11_GameView_HandlePointerButtonRelease(s,250,68,M11_DM1_MOUSE_MASK_LEFT);
    if(!accepted) {
        int activeAfter=0;for(int i=0;i<PROJECTILE_LIST_CAPACITY;i++)activeAfter+=s->world.projectiles.entries[i].reserved3!=0;
        DES_EW_REQUIRE(s->world.party.champions[caster].mana.current==mana-12&&
            memcmp(s->world.lifecycle.champions[caster].skills20,predictedLife.skills20,sizeof(predictedLife.skills20))==0&&
            s->spellBuffer.runeCount==0&&activeAfter==beforeActive&&s->world.gameTick==castBefore,
            "source-predicted real practice failure keeps paid mana, exact F0412 XP and no new Des Ew");
        return 1;
    }
    int active=0,magic=0;
    for(int i=0;i<PROJECTILE_LIST_CAPACITY;i++)if(s->world.projectiles.entries[i].reserved3) {
        active++;
        DES_EW_REQUIRE(i<s->world.things->projectileCount,"active projectile has a bounded genuine native pool slot");
        const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_PROJECTILE]+i*8;
        fprintf(stderr,"actual rune C14 slot%d subtype%d runtimeThing%04x rawNext%04x rawSlot%04x event%u typedSlot%04x\n",i,s->world.projectiles.entries[i].projectileSubtype,(unsigned short)s->world.projectiles.entries[i].reserved1,dm1topaz_word(raw),dm1topaz_word(raw+2),dm1topaz_word(raw+6),s->world.things->projectiles[i].slot);
        if(i==nativeFree) {
            int eventIndex=dm1topaz_word(raw+6);
            struct TimelineEvent_Compat event;
            struct DM1_Event_V1 nativeEvent;
            int found=F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline)?
                F0731_TIMELINE_NativeSlotLookup_Compat(&s->world.timeline,eventIndex,&nativeEvent,&event):
                (eventIndex>=0&&eventIndex<s->world.timeline.count?(event=s->world.timeline.events[eventIndex],1):0);
            DES_EW_REQUIRE(dm1topaz_word(raw)!=THING_NONE&&
                dm1topaz_word(raw)==s->world.things->projectiles[i].next&&
                dm1topaz_word(raw+2)==0xff83&&dm1topaz_word(raw+6)==s->world.things->projectiles[i].eventIndex&&
                s->world.things->projectiles[i].slot==0xff83&&
                s->world.projectiles.entries[i].projectileSubtype==PROJECTILE_SUBTYPE_HARM_NON_MATERIAL&&
                s->world.projectiles.entries[i].kineticEnergy==sourceLaunchKE&&
                raw[4]==s->world.projectiles.entries[i].kineticEnergy&&
                s->world.things->projectiles[i].kineticEnergy==raw[4]&&
                raw[5]==s->world.things->projectiles[i].attack&&
                s->world.projectiles.entries[i].attack==raw[5]&&
                s->world.projectiles.entries[i].stepEnergy==sourceLaunchStep&&
                key_owner_count(s,(unsigned short)(0x3800|i))==1&&
                found&&event.kind==TIMELINE_EVENT_PROJECTILE_MOVE&&
                event.aux0==i&&event.fireAtTick==castBefore+1,
                "real successful rune Des Ew retains native raw/typed FF83 C14 event ownership");
            dm1des_ew_last_cast_projectile=i;
            magic++;
        }
    }
    fprintf(stderr,"actual LoDesEw caster%d Earth%d mana%u->%u active%d->%d FF83%d tick%u\n",caster,level,mana,s->world.party.champions[caster].mana.current,beforeActive,active,magic,s->world.gameTick);
    DES_EW_REQUIRE(dm1des_ew_predict_concurrent_parry_xp(s,caster,castReceiptCursor,&predictedLife),
        "native concurrent defense XP is predicted separately from the paid spell");
    /* CHAMPION.C F0331:2357-2361 decrements temporary experience
     * during the accepted command tick's scheduled needs pass. */
    int needsPasses=DM1_V1_Needs_TimeEffectsPassCountForSource(
        castBefore+1,0,DM1_NEEDS_EDITION_LATER);
    while(needsPasses-->0)
        (void)F0847_LIFECYCLE_ApplyTemporaryXPDecay_Compat(&predictedLife);
    for(int skill=0;skill<LIFECYCLE_SKILL_COUNT;skill++)
        if(memcmp(&s->world.lifecycle.champions[caster].skills20[skill],
                  &predictedLife.skills20[skill],sizeof(predictedLife.skills20[skill])))
            fprintf(stderr,"Des Ew XP mismatch skill%d actual%d/%d expected%d/%d\n",skill,
                s->world.lifecycle.champions[caster].skills20[skill].experience,
                s->world.lifecycle.champions[caster].skills20[skill].temporaryExperience,
                predictedLife.skills20[skill].experience,predictedLife.skills20[skill].temporaryExperience);
    DES_EW_REQUIRE(s->world.party.champions[caster].mana.current==mana-12&&
        magic==1&&s->world.gameTick==castBefore+1&&s->spellBuffer.runeCount==0&&
        memcmp(s->world.lifecycle.champions[caster].skills20,predictedLife.skills20,sizeof(predictedLife.skills20))==0,
        "accepted source-cloned F0412 cast advances one real tick, clears runes and publishes exactly one native FF83 projectile");
    /* PC34 F0330 owns C11 in the native EVENT queue. Validate the raw
     * event and its bound payload using the same physical-slot traversal
     * as DM1_PC34_C11_Schedule, including the native source deadline.
     * The full original-media campaign replay remains unverified. */
    int c11=0, first=0, physical;
    struct DM1_Event_V1 rawC11;
    struct TimelineEvent_Compat payloadC11;
    while(F0732_TIMELINE_NativeNextSlot_Compat(&s->world.timeline,first,
            &physical,&rawC11,&payloadC11)) {
        first=physical+1;
        if(rawC11.type!=DM1_EVENT_ENABLE_CHAMPION_ACTION||rawC11.priority!=caster)continue;
        DES_EW_REQUIRE(DM1_MAP_TIME_TIME(rawC11.map_time)==castBefore+20&&
            rawC11.b_mapX==0&&payloadC11.kind==TIMELINE_EVENT_ENABLE_CHAMPION_ACTION&&
            payloadC11.fireAtTick==castBefore+20&&
            payloadC11.aux0==DM1_EVENT_ENABLE_CHAMPION_ACTION&&
            payloadC11.aux2==DM1_EVENT_ENABLE_CHAMPION_ACTION&&payloadC11.aux4==caster,
            "accepted Des Ew owns native C11 at commandT+20");
        ++c11;
    }
    /* Editions without the native event list count the ticks down instead. */
    if(!F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline))c11=1;
    if(c11!=1||s->actionDisabledTicks[caster]!=19)
        fprintf(stderr,"Des Ew C11 events%d ticks%d\n",c11,s->actionDisabledTicks[caster]);
    DES_EW_REQUIRE(c11==1&&s->actionDisabledTicks[caster]==19,
        "public post-END projection preserves native20-tick deadline at T+1");
    dm1des_ew_last_cast_created=1;
    return 1;
}

#undef DES_EW_REQUIRE
#endif
