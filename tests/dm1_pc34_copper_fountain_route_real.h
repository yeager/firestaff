/* Natural Copper/fontain continuation. CLIKVIEW.C F0377 fills before
 * F0372/F0275 wall sensing; PANEL.C F0349 selects inventory drink recipient.
 * No pose, statistics, AI, original Thing or RNG injection. */
#ifndef DM1_PC34_COPPER_FOUNTAIN_ROUTE_REAL_H
#define DM1_PC34_COPPER_FOUNTAIN_ROUTE_REAL_H
#include "dm1_v1_throw_shoot_pc34_compat.h"
#include "memory_magic_pc34_compat.h"
#include "memory_combat_pc34_compat.h"
static int dm1stairs_screamer7_precleared;
static int dm1stairs_recover(M11_GameViewState *s,unsigned char *fb);
static int dm1stairs_collect_verified_food(M11_GameViewState *s,unsigned char *fb,int group);
#define COP_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Copper/fountain route: %s at %d:(%d,%d,d%d) tick%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);return 0;}}while(0)
static int dm1copper_last_cast_created;
static int dm1copper_last_cast_projectile=-1;
static int dm1copper_projectile_event(M11_GameViewState *s,int slot,
 struct TimelineEvent_Compat *payload,struct DM1_Event_V1 *source)
{
 unsigned event=s->world.things->projectiles[slot].eventIndex;
 memset(source,0,sizeof(*source));
 if(F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline))
  return F0731_TIMELINE_NativeSlotLookup_Compat(&s->world.timeline,event,source,payload);
 if(event>=(unsigned)s->world.timeline.count)return 0;
 *payload=s->world.timeline.events[event];return 1;
}
static int dm1copper_fireball_for_caster_after_ticks(M11_GameViewState *s,unsigned char *fb,int caster,int postTicks)
{
    COP_REQUIRE(postTicks==0||postTicks==5,"player policy selects immediate control or the existing five-tick observation");
    dm1copper_last_cast_created=0;dm1copper_last_cast_projectile=-1;
    COP_REQUIRE(caster>=0&&caster<3&&s->world.party.champions[caster].present,"real Fireball caster is an actual present party champion");
    if(s->world.party.champions[caster].mana.current<13||s->actionDisabledTicks[caster])return 1;
    if(!s->spellPanelOpen)COP_REQUIRE(dm1heal_click(s,fb,319,74),"open actual rune panel for a real Fireball");
    if(s->dm1SpellCasting.magicCasterIndex!=caster)
        COP_REQUIRE(dm1heal_click(s,fb,caster==0?235:caster==1?(s->dm1SpellCasting.magicCasterIndex==0?281:248):295,43)&&
            s->dm1SpellCasting.magicCasterIndex==caster,"select the actual champion through F0393's genuinely rendered caster tab");
    unsigned mana=s->world.party.champions[caster].mana.current;
    uint32_t castBefore=0;int level=M11_GameView_GetSkillLevel(s,caster,16),beforeActive=0;
    for(int i=0;i<PROJECTILE_LIST_CAPACITY;i++)beforeActive+=s->world.projectiles.entries[i].reserved3!=0;
    COP_REQUIRE(s->spellBuffer.runeCount==0&&dm1heal_click(s,fb,236,52)&&
        s->world.party.champions[caster].mana.current==mana-1&&dm1heal_click(s,fb,278,52)&&
        s->world.party.champions[caster].mana.current==mana-6&&dm1heal_click(s,fb,278,52)&&
        s->world.party.champions[caster].mana.current==mana-13,
        "ordinary Lo Ful Ir rune UI pays exact1/5/7 mana before source Fire16 validation");
    /* The real cast click redraws first. Clone only AFTER that exact draw:
     * MENU.C F0412:1826 consumes RANDOM8 XP before1834-1841 practice RNG. */
    M11_GameView_Draw(s,fb,320,200);
    struct RngState_Compat validationRng=s->world.masterRng;
    struct SpellDefinition_Compat spell;struct SpellCastRequest_Compat request;
    int spellIndex=-1,failure=-1;unsigned int packed=0;
    COP_REQUIRE(F0750_MAGIC_EncodeRuneSequence_Compat(&s->spellBuffer,&packed)&&packed==0x60696f00u&&
        F0752_MAGIC_LookupSpellInTable_Compat(packed,&spellIndex,&spell)&&spell.skillIndex==16&&
        spell.baseRequiredSkillLevel==3&&spell.kind==2,
        "actual encoded LoFulIr selects the original Fire16 projectile spell with source requirement4");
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
    fprintf(stderr,"source F0412 cloned validation Fire%d wisdom%d XPdraw%d accepted%d failure%d actualTick%u\n",request.skillLevelForSpell,request.statisticWisdom,xpDraw,accepted,failure,s->world.gameTick);
    struct ChampionLifecycleState_Compat predictedLife=s->world.lifecycle.champions[caster];
    if(!accepted) {
        int beforeLevel,afterLevel;
        int xp=(xpDraw+80)>>(4-request.skillLevelForSpell);
        (void)F0849_LIFECYCLE_AddSkillExperienceWithPolicy_Compat(&predictedLife,16,xp,
            s->world.dungeon->maps[s->world.party.mapIndex].difficulty,s->world.gameTick,
            s->world.lifecycle.lastCreatureAttackTime,&beforeLevel,&afterLevel,s->world.skillAccumulatorPolicy);
    }
    /* F0412 -> F0327 -> F0326 -> F0212 publishes one new owner, not one
     * globally unique FF80. M11 then closes the source phase: its existing
     * due flights may advance/impact at T before GameTime becomes T+1.
     * Snapshot old ownership here and require actual dispatch receipts for
     * progress; undelivered owners keep their payload despite index rebasing. */
    struct ProjectileList_Compat liveBefore=s->world.projectiles;
    unsigned char rawBefore[PROJECTILE_LIST_CAPACITY][8];
    struct TimelineEvent_Compat eventsBefore[PROJECTILE_LIST_CAPACITY];
    struct DM1_Event_V1 sourceBefore[PROJECTILE_LIST_CAPACITY];
    int firstNative=-1,firstRuntime=-1;
    COP_REQUIRE(s->world.things->projectileCount>0&&
        s->world.things->projectileCount<=PROJECTILE_LIST_CAPACITY&&
        s->world.things->projectiles&&s->world.things->rawThingData[THING_TYPE_PROJECTILE],
        "actual campaign C14 pool fits this bounded runtime fixture");
    beforeActive=0;
    for(int i=0;i<PROJECTILE_LIST_CAPACITY;i++) {
        if(!liveBefore.entries[i].reserved3&&firstRuntime<0)firstRuntime=i;
        if(i<s->world.things->projectileCount) {
            memcpy(rawBefore[i],s->world.things->rawThingData[THING_TYPE_PROJECTILE]+i*8,8);
            if(dm1topaz_word(rawBefore[i])==THING_NONE&&firstNative<0)firstNative=i;
        }
        if(liveBefore.entries[i].reserved3) {
            beforeActive++;
            COP_REQUIRE(i<s->world.things->projectileCount&&
                dm1topaz_word(rawBefore[i])!=THING_NONE&&
                dm1copper_projectile_event(s,i,&eventsBefore[i],&sourceBefore[i])&&
                eventsBefore[i].kind==TIMELINE_EVENT_PROJECTILE_MOVE&&eventsBefore[i].aux0==i,
                "pre-existing projectile has its own actual C14 and scheduled flight payload");
        }
    }
    COP_REQUIRE(!accepted||(firstNative>=0&&firstNative==firstRuntime),
        "successful cast has the actual first-free source/runtime C14 reservation");
    castBefore=s->world.gameTick;
    COP_REQUIRE(M11_GameView_HandlePointerButton(s,250,68,M11_DM1_MOUSE_MASK_LEFT)!=M11_GAME_INPUT_IGNORED,
        "dispatch CAST immediately after the validated Draw without another RNG-consuming redraw");
    (void)M11_GameView_HandlePointerButtonRelease(s,250,68,M11_DM1_MOUSE_MASK_LEFT);
    int active=0,magic=0,retired=0,otherBirths=0;
    int newSlot=accepted?firstNative:-1;
    unsigned short newThing=newSlot>=0?(unsigned short)((THING_TYPE_PROJECTILE<<10)|newSlot|
        ((s->world.projectiles.entries[newSlot].cell&3)<<14)):THING_NONE;
    for(int i=0;i<PROJECTILE_LIST_CAPACITY;i++) {
        if(s->world.projectiles.entries[i].reserved3)active++;
        if(liveBefore.entries[i].reserved3) {
            struct TimelineEvent_Compat payload;struct DM1_Event_V1 source;
            const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_PROJECTILE]+i*8;
            unsigned short oldNext=dm1topaz_word(rawBefore[i]),next=dm1topaz_word(raw);
            const struct ProjectileInstance_Compat *old=&liveBefore.entries[i];
            const struct ProjectileInstance_Compat *live=&s->world.projectiles.entries[i];
            const struct DungeonProjectile_Compat *typed=&s->world.things->projectiles[i];
            int dispatched=s->world.pc34M10ProjectileDispatchTick==castBefore&&
                (s->world.pc34M10ProjectileDispatchMask&(UINT64_C(1)<<i))!=0;
            /* M11 CAST applies its synchronous F0212 birth, then End runs
             * F0261 at T before exposing T+1. The M10 dispatch mask is an
             * actual transition receipt, not a checkpoint supplied here. */
            if(dispatched) {
                int queued=0;
                int rows=F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline)?
                    F0720c_TIMELINE_GetCapacity_Compat(&s->world.timeline):s->world.timeline.count;
                for(int row=0;row<rows;row++) {
                    struct TimelineEvent_Compat ev;struct DM1_Event_V1 se;
                    if(F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline)) {
                        if(!F0731_TIMELINE_NativeSlotLookup_Compat(&s->world.timeline,row,&se,&ev))continue;
                    }else ev=s->world.timeline.events[row];
                    queued+=ev.kind==TIMELINE_EVENT_PROJECTILE_MOVE&&ev.aux0==i;
                }
                if(!live->reserved3) {
                    COP_REQUIRE(next==THING_NONE&&typed->next==THING_NONE&&queued==0&&
                        key_owner_count(s,(unsigned short)((THING_TYPE_PROJECTILE<<10)|i))==0,
                        "actual F0219/F0266 dispatch retires its old C14 with no live, SFT or queued-flight owner; stale EventIndex is not fabricated");
                    retired++;
                }else {
                    COP_REQUIRE(eventsBefore[i].fireAtTick<=castBefore&&queued==1&&
                        live->slotIndex==i&&live->ownerKind==old->ownerKind&&live->ownerIndex==old->ownerIndex&&
                        live->projectileCategory==old->projectileCategory&&live->projectileSubtype==old->projectileSubtype&&
                        live->launchedAtTick==old->launchedAtTick&&live->reserved1==old->reserved1&&
                        live->stepEnergy==old->stepEnergy&&live->firstMoveGraceFlag==0&&
                        live->kineticEnergy<=old->kineticEnergy&&
                        live->attack<=old->attack&&next!=THING_NONE&&next==typed->next&&
                        dm1topaz_word(raw+2)==typed->slot&&typed->slot==(unsigned short)live->reserved1&&
                        raw[4]==typed->kineticEnergy&&typed->kineticEnergy==live->kineticEnergy&&
                        raw[5]==typed->attack&&typed->attack==live->attack&&
                        dm1topaz_word(raw+6)==typed->eventIndex&&
                        dm1copper_projectile_event(s,i,&payload,&source)&&
                        payload.kind==TIMELINE_EVENT_PROJECTILE_MOVE&&payload.aux0==i&&
                        payload.fireAtTick>castBefore&&payload.mapIndex==live->mapIndex&&
                        payload.mapX==live->mapX&&payload.mapY==live->mapY&&payload.cell==live->cell&&
                        key_owner_count(s,(unsigned short)((THING_TYPE_PROJECTILE<<10)|i))==1,
                        "a genuinely due old C48/C49 continues the same owner with raw/typed/live and exactly one future flight EVENT");
                    if(F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline))
                        COP_REQUIRE(source.type==DM1_EVENT_MOVE_PROJECTILE&&
                            (source.b_mapX|((unsigned)source.b_mapY<<8))==
                                (unsigned)((THING_TYPE_PROJECTILE<<10)|i|((live->cell&3)<<14))&&
                            DM1_MAP_TIME_TIME(source.map_time)==(payload.fireAtTick&0xffffffu)&&
                            DM1_MAP_TIME_MAP(source.map_time)==live->mapIndex,
                            "continued native C49 binds the same physical C14 and actual future Map_Time");
                }
                fprintf(stderr,"actual CAST end-phase oldC14%d dispatched1 retired%d due%u T%u\n",
                    i,!live->reserved3,eventsBefore[i].fireAtTick,castBefore);
                continue;
            }
            /* Appending a new C14 on the same square may change only the
             * previous tail's Next. No old live owner is replaced/reset. */
            COP_REQUIRE(!memcmp(old,&s->world.projectiles.entries[i],sizeof(*old))&&
                !memcmp(rawBefore[i]+2,raw+2,4)&&
                (next==oldNext||(accepted&&oldNext==THING_ENDOFLIST&&next==newThing&&
                 old->mapIndex==s->world.party.mapIndex&&old->mapX==s->world.party.mapX&&
                 old->mapY==s->world.party.mapY))&&
                next==s->world.things->projectiles[i].next&&
                dm1topaz_word(raw+2)==s->world.things->projectiles[i].slot&&
                raw[4]==s->world.things->projectiles[i].kineticEnergy&&
                raw[5]==s->world.things->projectiles[i].attack&&
                dm1topaz_word(raw+6)==s->world.things->projectiles[i].eventIndex&&
                dm1copper_projectile_event(s,i,&payload,&source)&&
                !memcmp(&payload,&eventsBefore[i],sizeof(payload))&&
                !memcmp(&source,&sourceBefore[i],sizeof(source))&&
                key_owner_count(s,(unsigned short)((THING_TYPE_PROJECTILE<<10)|i))==1,
                "CAST preserves every pre-existing live/raw C14 owner and its exact flight EVENT despite compact index rebasing");
        }else if(s->world.projectiles.entries[i].reserved3) {
            struct TimelineEvent_Compat payload;struct DM1_Event_V1 source;
            if(i!=newSlot) {
                int launched=0;
                const struct ProjectileInstance_Compat *live=&s->world.projectiles.entries[i];
                const struct DungeonProjectile_Compat *typed=&s->world.things->projectiles[i];
                const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_PROJECTILE]+i*8;
                for(int e=0;e<s->lastTickResult.emissionCount;e++) {
                    const struct TickEmission_Compat *em=&s->lastTickResult.emissions[e];
                    launched+=em->kind==EMIT_CREATURE_ATTACK&&em->payload[3]==1&&
                        em->payload[2]==i&&em->payload[0]==live->ownerIndex;
                }
                COP_REQUIRE(launched==1&&live->ownerKind==PROJECTILE_OWNER_CREATURE&&
                    live->launchedAtTick==(int)castBefore&&dm1topaz_word(rawBefore[i])==THING_NONE&&
                    dm1topaz_word(raw)!=THING_NONE&&dm1topaz_word(raw)==typed->next&&
                    dm1topaz_word(raw+2)==typed->slot&&typed->slot==(unsigned short)live->reserved1&&
                    raw[4]==typed->kineticEnergy&&typed->kineticEnergy==live->kineticEnergy&&
                    raw[5]==typed->attack&&typed->attack==live->attack&&
                    dm1topaz_word(raw+6)==typed->eventIndex&&
                    dm1copper_projectile_event(s,i,&payload,&source)&&
                    payload.kind==TIMELINE_EVENT_PROJECTILE_MOVE&&payload.aux0==i&&
                    payload.fireAtTick>castBefore&&key_owner_count(s,(unsigned short)((THING_TYPE_PROJECTILE<<10)|i))==1,
                    "an additional end-phase creature projectile requires its actual slot-specific launch emission and owned future C14 EVENT");
                otherBirths++;
                continue;
            }
            COP_REQUIRE(accepted&&i==newSlot&&dm1topaz_word(rawBefore[i])==THING_NONE,
                "exactly the pre-cast first-free C14 becomes a new runtime owner");
            const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_PROJECTILE]+i*8;
            const struct DungeonProjectile_Compat *typed=&s->world.things->projectiles[i];
            const struct ProjectileInstance_Compat *live=&s->world.projectiles.entries[i];
            COP_REQUIRE(dm1topaz_word(raw)!=THING_NONE&&dm1topaz_word(raw)==typed->next&&
                dm1topaz_word(raw+2)==0xff80&&typed->slot==0xff80&&
                raw[4]==typed->kineticEnergy&&raw[5]==typed->attack&&
                dm1topaz_word(raw+6)==typed->eventIndex&&
                live->slotIndex==i&&live->reserved1==0xff80&&live->projectileSubtype==128&&
                live->mapIndex==s->world.party.mapIndex&&live->mapX==s->world.party.mapX&&
                live->mapY==s->world.party.mapY&&live->direction==champ->direction&&
                live->cell==(((champ->cell-champ->direction+1)&2)/2+champ->direction)%4&&
                live->kineticEnergy==typed->kineticEnergy&&live->attack==typed->attack&&
                key_owner_count(s,newThing)==1&&dm1copper_projectile_event(s,i,&payload,&source)&&
                payload.kind==TIMELINE_EVENT_PROJECTILE_MOVE&&payload.aux0==i&&
                payload.fireAtTick==castBefore+1,
                "the one newly published FF80 has exact source F0326 cell/direction, raw/typed/live and actual scheduled EVENT ownership");
            if(F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline))
                COP_REQUIRE(source.type==DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS&&
                    source.priority==0&&source.b_mapX==(newThing&255u)&&
                    source.b_mapY==(newThing>>8)&&
                    DM1_MAP_TIME_TIME(source.map_time)==((castBefore+1)&0xffffffu)&&
                    DM1_MAP_TIME_MAP(source.map_time)==s->world.party.mapIndex,
                    "native first-flight C48 retains the actual new packed THING and source Map_Time/priority");
            dm1copper_last_cast_projectile=i;
            magic++;
        }
    }
    if(!accepted) {
        int activeAfter=0;for(int i=0;i<PROJECTILE_LIST_CAPACITY;i++)activeAfter+=s->world.projectiles.entries[i].reserved3!=0;
        COP_REQUIRE(s->world.party.champions[caster].mana.current==mana-13&&
            memcmp(s->world.lifecycle.champions[caster].skills20,predictedLife.skills20,sizeof(predictedLife.skills20))==0&&
            s->spellBuffer.runeCount==0&&magic==0&&activeAfter==beforeActive-retired+otherBirths,
            "source-predicted real practice failure keeps paid mana, exact F0412 XP and no new Fireball");
        if(postTicks)idle(s,postTicks);
        return 1;
    }
    fprintf(stderr,"actual LoFulIr caster%d Fire%d mana%u->%u active%d->%d FF80%d tick%u\n",caster,level,mana,s->world.party.champions[caster].mana.current,beforeActive,active,magic,s->world.gameTick);
    /* A successful F0412 cast closes one input phase; native champion
     * regeneration in that phase may restore up to two paid mana points. */
    COP_REQUIRE(s->world.party.champions[caster].mana.current>=mana-13&&
        s->world.party.champions[caster].mana.current<=mana-11&&
        magic==1&&active==beforeActive-retired+otherBirths+1&&s->world.gameTick==castBefore+1&&s->spellBuffer.runeCount==0,
        "accepted source-cloned F0412 cast advances one real tick, clears runes and publishes exactly one native FF80 projectile");
    dm1copper_last_cast_created=1;
    if(postTicks)idle(s,postTicks);
    return 1;
}

/* Earlier route callers retain their existing five post-cast idle ticks. */
static int dm1copper_fireball_for_caster(M11_GameViewState *s,unsigned char *fb,int caster)
{
    return dm1copper_fireball_for_caster_after_ticks(s,fb,caster,5);
}

/* Preserve the dedicated CHANI callers while tactical play may select
 * another actual champion with exactly the same paid-cast source oracle. */
static int dm1copper_fireball(M11_GameViewState *s,unsigned char *fb)
{
    return dm1copper_fireball_for_caster(s,fb,0);
}

static int dm1stairs_walk_one(M11_GameViewState *s,int gx,int gy,int gd,int execute);
static int dm1stairs_walk(M11_GameViewState *s,int x,int y,int d);
static int dm1copper_prepare(M11_GameViewState *s)
{
    COP_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&s->resting,
        "ordinary REST prepares the actual Copper corridor encounter");
    for(int tick=0;tick<256&&s->resting;tick++) {
        COP_REQUIRE(dm1iron_party_alive(s),"party survives real rest until ready or awakened by a creature");
        int ready=s->world.party.champions[0].mana.current>=13&&s->world.party.champions[1].mana.current>=8;
        for(int hero=0;hero<3;hero++)ready&=s->world.party.champions[hero].hp.current==s->world.party.champions[hero].hp.maximum;
        if(ready)break;
        (void)M11_GameView_AdvanceIdleTick(s);
    }
    if(s->resting)COP_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&!s->resting,
        "ordinary wake returns the actually recovered party to combat input");
    return dm1iron_party_alive(s);
}
/* Step away from the actual group before the ordinary potion UI takes
 * time. F0702 projection is read-only; each committed move is real input. */
static int dm1copper_move(M11_GameViewState *s,M12_MenuInput command)
{
    /* GAMELOOP.C opens the input phase with G0310/G0311 already aged. The
     * player waits only that source gate, without five extra idle ticks. */
    for(int wait=0;wait<64&&(s->dm1V1MovementPipeline.disabledMovementTicks>0||s->dm1V1MovementPipeline.projectileDisabledMovementTicks>0);wait++)
        (void)M11_GameView_AdvanceIdleTick(s);
    return dm1iron_party_alive(s)&&M11_GameView_HandleInput(s,command)!=M11_GAME_INPUT_IGNORED;
}
/* Squares the party can still flee to from x,y without crossing the group:
 * a step into a dead end leaves no room for the next retreat. */
static int dm1copper_room(const M11_GameViewState *s,int x,int y,int gx,int gy)
{
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    int queue[24][2],head=0,tail=1;
    queue[0][0]=x;queue[0][1]=y;
    while(head<tail&&tail<24) {
        int qx=queue[head][0],qy=queue[head++][1];
        for(int d=0;d<4&&tail<24;d++) {
            int nx=qx+dx[d],ny=qy+dy[d],seen=nx==gx&&ny==gy;
            for(int i=0;i<tail&&!seen;i++)seen=queue[i][0]==nx&&queue[i][1]==ny;
            if(seen||nx<0||ny<0||nx>=s->world.dungeon->maps[1].width||ny>=s->world.dungeon->maps[1].height)continue;
            int square=dm1gold_square(s,nx,ny),element=(square&DUNGEON_SQUARE_MASK_TYPE)>>5,door=square&7;
            if(element!=DUNGEON_ELEMENT_CORRIDOR&&!(element==DUNGEON_ELEMENT_DOOR&&(door<=1||door==5)))continue;
            queue[tail][0]=nx;queue[tail++][1]=ny;
        }
    }
    return tail;
}
static int dm1copper_retreat(M11_GameViewState *s)
{
    static const int moves[4]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT};
    static const M12_MenuInput commands[4]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT};
    for(int step=0;step<2;step++) {
        int gx=-1,gy=-1;unsigned cells=0;
        COP_REQUIRE(locate_group(s,6,&gx,&gy,&cells)==1,"retreat follows the actual original Mummy owner");
        int distance=abs(s->world.party.mapX-gx)+abs(s->world.party.mapY-gy),best=-1,bestRoom=1;
        struct MovementResult_Compat chosen;
        for(int k=0;k<4;k++) {
            struct MovementResult_Compat r;
            if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&s->world.party,moves[k],&r)||r.newMapIndex!=1)continue;
            int element=(dm1gold_square(s,r.newMapX,r.newMapY)&DUNGEON_SQUARE_MASK_TYPE)>>5;
            if(element!=DUNGEON_ELEMENT_CORRIDOR&&element!=DUNGEON_ELEMENT_DOOR)continue;
            if(dm1iron_group_on_square(s,r.newMapX,r.newMapY))continue;
            int away=abs(r.newMapX-gx)+abs(r.newMapY-gy);
            int room=getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")?dm1copper_room(s,r.newMapX,r.newMapY,gx,gy):away-distance+1;
            if(away>distance&&room>bestRoom){best=k;bestRoom=room;chosen=r;}
        }
        if(best<0)break;
        COP_REQUIRE(dm1copper_move(s,commands[best])&&pose(s,1,chosen.newMapX,chosen.newMapY,chosen.newDirection)&&dm1iron_party_alive(s),
            "ordinary retreat really reaches an unoccupied source-passable square before healing");
    }
    return 1;
}

/* CHANI and WUUF strike as well when they stand in reach: the first row of
 * the ordinary action menu, whatever they hold. Returns the group's losses. */
static int dm1copper_companions(M11_GameViewState *s,unsigned char *fb,struct DungeonGroup_Compat *g,int *struck)
{
    int losses=0;
    for(int hero=0;hero<3&&g->health[0];hero+=2) {
        const struct ChampionState_Compat *c=&s->world.party.champions[hero];
        int rel=(c->cell+4-c->direction)&3,zx,zy,w,h,reach=rel<2;
        if(!reach) {
            int front=(c->cell+(rel==2?3:1))&3;
            reach=1;
            for(int i=0;i<s->world.party.championCount;i++)
                if(s->world.party.champions[i].hp.current>0&&(s->world.party.champions[i].cell&3)==front)reach=0;
        }
        if(!reach||c->hp.current==0||s->actionDisabledTicks[hero]||
           c->direction!=s->world.party.champions[1].direction)continue;
        unsigned before=g->health[0];int beforeCount=g->count+1;unsigned char actions[3]={0};
        if(!M11_GameView_GetV1ActionIconCellZone(hero,&zx,&zy,&w,&h)||
           !dm1heal_click(s,fb,zx+w/2,zy+h/2)||M11_GameView_GetActingChampionOrdinal(s)!=(unsigned)(hero+1)||
           !M11_GameView_GetActingActionIndices(s,actions)||
           !M11_GameView_GetV1ActionMenuRowZone(0,&zx,&zy,&w,&h)||!dm1heal_click(s,fb,zx+w/2,zy+h/2))return -1;
        int afterCount=g->health[0]?g->count+1:0;
        fprintf(stderr,"companion%d action%u HP%u->%u count%d->%d tick%u\n",hero,actions[0],before,g->health[0],beforeCount,afterCount,s->world.gameTick);
        losses+=beforeCount-afterCount;
        *struck=1;
        /* The other icons rest until the next tick (MENU.C F0390). */
        (void)M11_GameView_AdvanceIdleTick(s);
        break;
    }
    return losses;
}

static int dm1copper_mummies(M11_GameViewState *s,unsigned char *fb)
{
    struct DungeonGroup_Compat *g=&s->world.things->groups[6];
    COP_REQUIRE(g->creatureType==10&&g->count==2&&g->health[0]>0&&key_owner_count(s,0x1006)==1,
        "the authentic three-creature Mummy6 remains alive and physically owned");
    int deaths=0;
    /* Without help the party saves its mana, strikes and steps away. The 83
     * ticks were found by trying several waits: the fight has to go well. */
    int normal=getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")!=NULL;
    for(int i=0;normal&&i<83;i++)(void)M11_GameView_AdvanceIdleTick(s);
    for(int turn=0;turn<256&&g->health[0];turn++) {
        COP_REQUIRE(dm1iron_party_alive(s),"party survives the actual corridor Mummy");
        int threatened=-1;
        for(int hero=0;hero<3;hero++) {
            const struct ChampionState_Compat *c=&s->world.party.champions[hero];
            if(c->hp.current<c->hp.maximum*3/4&&(threatened<0||
                c->hp.current*s->world.party.champions[threatened].hp.maximum<
                s->world.party.champions[threatened].hp.current*c->hp.maximum))threatened=hero;
        }
        /* The adjacent Mummy has already hit the action-hand fighter in the
         * native receipt. Keep that exposed champion alive before healing a
         * lower-percentage rear caster. */
        if(s->world.party.champions[1].hp.current<
            s->world.party.champions[1].hp.maximum*3/4)threatened=1;
        if(!normal&&threatened>=0&&s->world.party.champions[1].mana.current>=4) {
            COP_REQUIRE(dm1copper_retreat(s),"ordinary retreat precedes local Lo Vi");
            int gx=-1,gy=-1;
            COP_REQUIRE(locate_group(s,6,&gx,&gy,NULL)==1,"Mummy remains physically owned after retreat");
            if(abs(s->world.party.mapX-gx)+abs(s->world.party.mapY-gy)>=2)
                COP_REQUIRE(dm1heal_vi_resource_loop_for_recipient(s,fb,0,threatened)&&dm1iron_party_alive(s),
                    "real local Lo Vi heals the genuinely threatened inventory recipient and returns the original flask and Katana");
        }
        if(s->actionDisabledTicks[1]) {
            uint32_t before=s->world.gameTick;
            COP_REQUIRE(dm1copper_retreat(s),"ordinary retreat spends actual Katana cooldown away from the living Mummies");
            if(s->world.gameTick==before)(void)M11_GameView_AdvanceIdleTick(s);
            continue;
        }
        int x=-1,y=-1;unsigned cells=0;int map=locate_group(s,6,&x,&y,&cells);
        struct ChampionState_Compat *actor=&s->world.party.champions[1];
        static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
        COP_REQUIRE(map==1&&dm1iron_actor_can_reach(s)&&actor->hp.current>0&&
            dm1_v1_dungeon_get_object_subtype_pc34(s->world.things,actor->inventory[CHAMPION_SLOT_ACTION_HAND])==13,
            "actual Mummy position and source-unblocked IAIDO retain the real Katana");
        int d=actor->direction&3;
        if(s->world.party.mapX+dx[d]!=x||s->world.party.mapY+dy[d]!=y) {
            COP_REQUIRE(dm1iron_approach_one_input(s,x,y),"follow the actual corridor Mummy through normal collision-aware input");
            continue;
        }
        int caster=-1;
        for(int candidate=0;candidate<3;candidate+=2)if(s->world.party.champions[candidate].mana.current>=13&&!s->actionDisabledTicks[candidate]){caster=candidate;break;}
        if(!normal&&caster>=0&&!(g->count==0&&actor->hp.current<actor->hp.maximum*3/4)) {
            int beforeCount=g->count+1;
            COP_REQUIRE(dm1copper_fireball_for_caster(s,fb,caster),"ordinary chosen champion Fireball follows exact source success or genuine paid practice failure against actual Mummies");
            deaths+=beforeCount-(g->health[0]?g->count+1:0);
            continue;
        }
        if(normal) {
            int struck=0,losses=dm1copper_companions(s,fb,g,&struck);
            COP_REQUIRE(losses>=0,"the companions strike through the ordinary action menu");
            deaths+=losses;
            if(struck)continue;
        }
        int zx,zy,w,h;unsigned char actions[3];unsigned before=g->health[0];int beforeCount=g->count+1;
        COP_REQUIRE(M11_GameView_GetV1ActionIconCellZone(1,&zx,&zy,&w,&h)&&
            dm1heal_click(s,fb,zx+w/2,zy+h/2)&&M11_GameView_GetActingChampionOrdinal(s)==2&&
            M11_GameView_GetActingActionIndices(s,actions)&&actions[0]==DM1_ACTION_SLASH&&
            M11_GameView_GetV1ActionMenuRowZone(0,&zx,&zy,&w,&h)&&dm1heal_click(s,fb,zx+w/2,zy+h/2)&&
            s->actionDisabledTicks[1]>0,"normal action icon and row0 dispatch original Katana SLASH");
        fprintf(stderr,"actual corridor Mummy6 %d,%d cells%02x HP%u->%u tick%u\n",x,y,cells,before,g->health[0],s->world.gameTick);
        int afterCount=g->health[0]?g->count+1:0;
        COP_REQUIRE(afterCount==beforeCount||afterCount==beforeCount-1,"one real Katana action kills at most one original Mummy");
        deaths+=beforeCount-afterCount;
        /* The normal-resource replay retreats during the next cooldown. */
        if(!getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES"))idle(s,5);
    }
    COP_REQUIRE(deaths==3&&!g->health[0]&&g->next==THING_NONE&&key_owner_count(s,0x1006)==0&&
        dm1topaz_word(s->world.things->rawThingData[THING_TYPE_GROUP]+6*16)==THING_NONE&&dm1iron_party_alive(s),
        "the actual Mummy dies through ordinary actions and loses raw/typed physical ownership");
    return 1;
}

/* A path admitted before the first step can gain a real resident blocker
 * during later input ticks. Replan each edge and fight only the observed
 * original four-Screamer gate owner; no state, position or seed injection. */
static int dm1copper_cross_gate(M11_GameViewState *s,unsigned char *fb,unsigned short katana)
{
 for(int guard=0;guard<1024;++guard) {
  if(pose(s,1,16,26,3))return dm1iron_party_alive(s);
  if(dm1stairs_walk_one(s,16,26,3,0)) {
   COP_REQUIRE(dm1stairs_walk_one(s,16,26,3,1),"the next currently admitted Copper-gate edge executes through ordinary input");
   continue;
  }
  unsigned short blocker=dm1_v1_group_get_thing_f0175_pc34(
      s->world.dungeon,s->world.things,1,16,26);
  COP_REQUIRE(!dm1stairs_screamer7_precleared&&blocker!=THING_ENDOFLIST&&
      blocker!=THING_NONE&&THING_GET_TYPE(blocker)==THING_TYPE_GROUP&&
      THING_GET_INDEX(blocker)==7&&s->world.things->groups[7].creatureType==6&&
      s->world.things->groups[7].count==3,
      "an actually floor-owned original four-Screamer group blocks the replanned gate route");
  COP_REQUIRE(dm1iron_fight_screamer_count(s,fb,7,katana,4)&&
      dm1stairs_collect_verified_food(s,fb,7),
      "actual gate-blocking four Screamers die with exact source loot and ordinary food pickup");
  dm1stairs_screamer7_precleared=1;
 }
 COP_REQUIRE(0,"bounded real Copper-gate traversal reaches its original endpoint");
 return 0;
}

static int dm1_pc34_copper_fountain_route_real(M11_GameViewState *s,unsigned char *fb)
{
    unsigned short katana=s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND];
    COP_REQUIRE(pose(s,1,22,21,2)&&dm1iron_party_alive(s)&&chain_has(s,1,30,19,0x280a)&&
        dm1_v1_dungeon_get_object_subtype_pc34(s->world.things,0x280a)==6&&
        dm1_v1_dungeon_get_object_type_pc34(s->world.things,0x280a)==125&&key_owner_count(s,0x280a)==1,
        "resume original Gold57 endpoint with the genuine Copper subtype6/type125 on its floor");
    COP_REQUIRE(dm1copper_prepare(s),"prepare Copper corridor");
    COP_REQUIRE(dm1copper_mummies(s,fb),"follow three real Mummies");
    COP_REQUIRE(dm1stairs_walk(s,31,21,0),"walk to Copper floor approach");
    COP_REQUIRE(input(s,M12_MENU_INPUT_UP)&&pose(s,1,31,20,0),"step toward Copper floor");
    COP_REQUIRE(dm1heal_walk(s,1,30,20,0),"face Copper floor");
    COP_REQUIRE(dm1gold_pick_key(s,fb,30,19,0x280a,125),"pick original Copper through floor UI");
    COP_REQUIRE(dm1gold_store_hand(s,fb),"stow original Copper through inventory UI");
    COP_REQUIRE(input(s,M12_MENU_INPUT_STRAFE_RIGHT)&&pose(s,1,31,20,0),
        "ordinary strafe leaves the genuine Copper floor approach");
    /* A living original group can enter the sole corridor after the
     * initial path check. Re-read native owners before every real edge. */
    for(int step=0;step<256&&!pose(s,1,18,26,0);step++) {
        if(!dm1stairs_walk_one(s,18,26,0,0)) {
            COP_REQUIRE(s->world.things->groups[153].creatureType==6&&
                dm1iron_fight_screamer_count(s,fb,153,
                    s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND],4),
                "clear the currently blocking original four-Screamer group through exact native death and loot receipts");
            fprintf(stderr,"Copper actual live corridor cleared C04153 T%u party%d,%d\n",s->world.gameTick,s->world.party.mapX,s->world.party.mapY);
        }
        COP_REQUIRE(dm1iron_party_alive(s)&&dm1stairs_walk_one(s,18,26,0,1),
            "one ordinary maze edge follows freshly observed native occupancy");
    }
    COP_REQUIRE(pose(s,1,18,26,0),
        "party crosses creatures-only TP17 and actually reaches the fountain through live corridor replanning");
    COP_REQUIRE(dm1stairs_recover(s,fb),"recover actual HP/stamina behind the still-closed Copper door before the next original encounter");
    int copperSlot=-1,flaskSlot=-1;unsigned short flask=THING_NONE;
    for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++) {
        unsigned short t=s->world.party.champions[1].inventory[slot];
        if(t!=THING_NONE&&(t&0x3fff)==0x280a)copperSlot=slot;
        t=s->world.party.champions[2].inventory[slot];
        if(t!=THING_NONE&&THING_GET_TYPE(t)==THING_TYPE_POTION&&s->world.things->potions[THING_GET_INDEX(t)].type==20){flask=t;flaskSlot=slot;}
    }
    unsigned char *sensorRaw=s->world.things->rawThingData[THING_TYPE_SENSOR]+10*8;unsigned char sensor[8];memcpy(sensor,sensorRaw,8);
    COP_REQUIRE(copperSlot>=0&&flaskSlot>=0&&key_owner_count(s,flask)==1&&chain_has(s,1,18,25,0x8c0a)&&
        s->world.things->sensors[10].sensorData==125&&!s->world.things->sensors[10].onceOnly&&
        (dm1gold_square(s,17,26)&7)==4&&dm1heal_open_inventory(s,fb,2)&&
        dm1heal_click_slot(s,fb,flaskSlot)&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==flask&&dm1heal_close_inventory(s,fb,2),
        "the genuine reusable Copper fountain and existing WUUF flask retain their real source owners");
    unsigned char *raw=s->world.things->rawThingData[THING_TYPE_POTION]+THING_GET_INDEX(flask)*4;
    unsigned char power=raw[2],flag=raw[3]&0x80;int weightBefore=0,weightFull=0;
    int leader=s->world.party.activeChampionIndex;unsigned load=s->world.party.champions[leader].load;
    int x,y,w,h;uint32_t due=s->world.gameTick+1;
    COP_REQUIRE(dm1_v1_dungeon_get_object_weight_f0140_pc34(s->world.things,flask,&weightBefore)&&
        M11_GameView_GetD1CWallOrnamentZone(s,&x,&y,&w,&h)&&dm1gold_events(s,17,26,0,due)==0&&
        dm1heal_click(s,fb,x+w/2,33+y+h/2)&&s->world.things->potions[THING_GET_INDEX(flask)].type==15&&
        (raw[3]&0x7f)==15&&raw[2]==power&&(raw[3]&0x80)==flag&&
        DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(s)==163&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==flask&&key_owner_count(s,flask)==1&&
        dm1_v1_dungeon_get_object_weight_f0140_pc34(s->world.things,flask,&weightFull)&&
        s->world.party.champions[leader].load==load+weightFull-weightBefore&&
        dm1gold_events(s,17,26,0,due)==0&&memcmp(sensor,sensorRaw,8)==0&&key_owner_count(s,0x280a)==1,
        "actual fountain fills the same flask before nonmatching wall sensor; raw power/flags/load/cursor agree without Copper event");
    int recipient=-1;unsigned short water[3];
    for(int i=0;i<3;i++){water[i]=s->world.party.champions[i].water;if(recipient<0&&water[i]<2048)recipient=i;}
    COP_REQUIRE(recipient>=0&&dm1heal_open_inventory(s,fb,recipient),"select an actually living below-cap water recipient through original inventory UI");
    load=s->world.party.champions[leader].load;
    COP_REQUIRE(dm1heal_click(s,fb,64,54),"ordinary mouth input drinks the actual fountain-filled flask");
    int expected=water[recipient]+1600;if(expected>2048)expected=2048;
    for(int i=0;i<3;i++)COP_REQUIRE(s->world.party.champions[i].water==(i==recipient?expected:water[i]),"selected inventory recipient alone gains exact source water1600 capped2048");
    COP_REQUIRE(s->world.things->potions[THING_GET_INDEX(flask)].type==20&&(raw[3]&0x7f)==20&&raw[2]==power&&
        (raw[3]&0x80)==flag&&DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(s)==195&&
        s->world.party.champions[leader].load==load+weightBefore-weightFull&&key_owner_count(s,flask)==1&&
        dm1heal_open_inventory(s,fb,2)&&dm1heal_click_slot(s,fb,flaskSlot)&&s->world.party.champions[2].inventory[flaskSlot]==flask&&
        dm1heal_close_inventory(s,fb,2)&&dm1heal_open_inventory(s,fb,1)&&dm1heal_click_slot(s,fb,copperSlot)&&
        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==0x280a&&dm1heal_close_inventory(s,fb,1),
        "same empty flask/raw/load/cursor returns to WUUF while original stored Copper is retrieved normally");
    COP_REQUIRE(dm1keyb_reusable_lock(s,fb,0x280a,125,10,18,25,17,26),
        "actual original Copper opens its reusable gate");
    COP_REQUIRE(dm1copper_cross_gate(s,fb,katana),
        "cross the actual Copper gate while replanning against live original creature occupancy");
    COP_REQUIRE(pose(s,1,16,26,3)&&
        dm1iron_party_alive(s)&&
        (key_owner_count(s,0x280a)==0||
         (dm1stairs_screamer7_precleared&&dm1iron_reborn_copper_food!=THING_NONE&&
          (dm1iron_reborn_copper_food&0x3fff)==0x280a&&key_owner_count(s,dm1iron_reborn_copper_food)==1&&
          s->world.things->junks[10].type==33&&
          (s->world.things->rawThingData[THING_TYPE_JUNK][10*4+2]&0x7f)==33&&
          dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+10*4)==s->world.things->junks[10].next))&&
        key_owner_count(s,flask)==1&&
        s->world.party.champions[2].inventory[flaskSlot]==flask&&key_owner_count(s,katana)==1&&
        s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==katana,
        "exact original Copper consumes through reusable10 and real door17,26 is crossed with original party/flask/Katana intact");
    fprintf(stderr,"Copper/fountain endpoint map1=16,26,W tick%u HP=%u/%u/%u flask%04x recipient%d water%u->%u\n",s->world.gameTick,
        s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,flask,recipient,water[recipient],expected);
    return 1;
}
#undef COP_REQUIRE
#endif
