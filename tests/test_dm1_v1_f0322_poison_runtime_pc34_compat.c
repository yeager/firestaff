/* Native PC34 poison transactions. PROJEXPL.C F0230:1403-1407 applies
 * vitality-adjusted creature poison through CHAMPION.C F0322:1945-1962;
 * TIMELINE.C:1991-1994 predecrements C75 before that same RNG-free owner.
 * This is a synthetic raw-owner regression, not an original-media proof. */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include "dm1_v1_group_active_state_pc34_compat.h"
#include "dm1_v1_skill_experience_pc34_compat.h"
#include "memory_mov05_f0284_cell_rotation_pc34_compat.h"
#include "dm1_v1_event_timer_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"
#include "dm1_pc34_c75_native_timeline.h"
#include "dm1_pc34_door_square_native_timeline.h"
#include <stdio.h>
#include <string.h>

static int expect(int value,const char* label)
{
    if(!value) fprintf(stderr,"FAIL: %s\n",label);
    return value;
}
static void word(unsigned char* p,unsigned int n) { p[0]=(unsigned char)n;p[1]=(unsigned char)(n>>8); }

typedef struct {
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonThings_Compat things;
    struct DungeonMapDesc_Compat maps[2];
    struct DungeonMapTiles_Compat tiles[2];
    struct DungeonGroup_Compat group;
    unsigned char squares[2][9],rawGroup[16];
    unsigned short heads[1],columns[6];
} Fixture;

static int setup(Fixture* f)
{
    struct TickResult_Compat admission;
    memset(f,0,sizeof(*f));
    if(!F0881_WORLD_InitDefault_Compat(&f->world,1)) return 0;
    f->dungeon.loaded=f->dungeon.tilesLoaded=1; f->dungeon.header.mapCount=2;
    f->dungeon.maps=f->maps; f->dungeon.tiles=f->tiles;
    f->dungeon.dungeonColumnCount=6;
    f->dungeon.columnsCumulativeSquareFirstThingCount=f->columns;
    f->dungeon.header.thingCounts[THING_TYPE_GROUP]=1;
    for(int m=0;m<2;++m) {
        f->maps[m].width=f->maps[m].height=3; f->maps[m].level=(unsigned char)m;
        f->maps[m].difficulty=1; f->maps[m].creatureTypeCount=1;
        f->maps[m].allowedCreatureTypes[0]=15;
        f->tiles[m].squareData=f->squares[m]; f->tiles[m].squareCount=9;
        memset(f->squares[m],0x20,9);
    }
    f->squares[0][4]=0x30;
    f->columns[0]=f->columns[1]=0;
    f->columns[2]=f->columns[3]=f->columns[4]=f->columns[5]=1;
    f->heads[0]=THING_TYPE_GROUP<<10;
    f->things.loaded=1; f->things.squareFirstThings=f->heads;
    f->things.squareFirstThingCount=1;
    f->things.groups=&f->group; f->things.groupCount=f->things.thingCounts[THING_TYPE_GROUP]=1;
    f->things.rawThingData[THING_TYPE_GROUP]=f->rawGroup;
    f->group.next=f->group.slot=THING_ENDOFLIST;
    f->group.creatureType=15; f->group.cells=0xff; f->group.direction=2;
    f->group.health[0]=500;
    word(f->rawGroup,THING_ENDOFLIST); word(f->rawGroup+2,THING_ENDOFLIST);
    f->rawGroup[4]=15; f->rawGroup[5]=0xff;
    word(f->rawGroup+6,500); word(f->rawGroup+14,2<<8);
    f->world.dungeon=&f->dungeon; f->world.things=&f->things; f->world.ownsDungeon=0;
    f->world.gameTick=f->world.timeline.nowTick=100;
    f->world.partyMapIndex=f->world.party.mapIndex=0; f->world.newPartyMapIndex=-1;
    f->world.party.mapX=1; f->world.party.mapY=2; f->world.party.championCount=1;
    f->world.party.champions[0].present=1;
    f->world.party.champions[0].hp.current=f->world.party.champions[0].hp.maximum=500;
    f->world.party.champions[0].stamina.current=f->world.party.champions[0].stamina.maximum=500;
    f->world.party.champions[0].cell=0;
    for(int i=0;i<CHAMPION_ATTR_COUNT;++i) f->world.party.champions[0].attributes[i]=50;
    for(int i=0;i<CHAMPION_SLOT_COUNT;++i) f->world.party.champions[0].inventory[i]=THING_NONE;
    memset(&admission,0,sizeof(admission));
    if(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f->world,&admission)!=1) return 0;
    /* Source-shaped idle ATTACK precondition after real F0195 admission.
     * Raw/typed C04, ACTIVE_GROUP identity and native directions agree;
     * no diagnostic creature tick or fabricated damage receipt is used. */
    f->group.behavior=DM1_BEHAVIOR_ATTACK;
    word(f->rawGroup+14,(2<<8)|DM1_BEHAVIOR_ATTACK);
    f->world.creatureAI[0].stateKind=AI_STATE_ATTACK;
    memset(f->world.creatureAI[0].aspect,0,sizeof(f->world.creatureAI[0].aspect));
    f->world.timeline.count=0;
    return f->world.creatureAICount==1 && f->world.creatureAI[0].reserved0==0 &&
        f->world.pc34ActiveGroupSourceSlotValid[0] && f->world.pc34ActiveGroupDirections[0]==2;
}

/* Use already source-locked F0200/F0209/F0230 prefix primitives, then clone
 * PROJEXPL.C:1406 explicitly. The resolver's poisoned output is deliberately
 * NOT the oracle: its raw-poison shortcut is one of the baseline defects. */
static int bite_oracle(Fixture* f,uint32_t seed,int* damage,int* wounds,int* poison,uint32_t* finalSeed)
{
    struct DM1GroupBehaviorContext_Compat ctx;
    struct DM1ActiveGroup_Compat active;
    struct DM1BehaviorResult_Compat behavior;
    struct CombatantCreatureSnapshot_Compat attacker;
    struct CombatantChampionSnapshot_Compat defender;
    struct CombatResult_Compat combat;
    struct RngState_Compat rng={seed},saved=f->world.masterRng;
    DM1_V1_F0179_CreatureAspectUpdateReceipt_PC34 aspect;
    int cell,coin,adjusted,calls=0;
    memset(&ctx,0,sizeof(ctx)); memset(&active,0,sizeof(active));
    memset(&attacker,0,sizeof(attacker)); memset(&defender,0,sizeof(defender));
    ctx.currentGroupMapX=ctx.currentGroupMapY=1;
    ctx.partyMapX=1; ctx.partyMapY=2; ctx.partyChampionCount=1;
    ctx.currentGroupDistanceToParty=1; ctx.creatureType=15;
    ctx.groupBehavior=DM1_BEHAVIOR_ATTACK; ctx.eventType=DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0;
    ctx.currentTickLow=100;
    if(!F0890d_ORCH_GetCreatureInfoForWorld_Compat(&f->world,15,&ctx.creatureInfo)) return 0;
    ctx.creatureSize=ctx.creatureInfo.attributes&DM1_ATTR_SIZE_MASK;
    ctx.movementTicks=ctx.creatureInfo.movementTicks;
    if(!F0228_DM1_GROUP_GetDirectionsWhereDestinationIsVisibleFromSource_Compat(
        1,1,1,2,&rng,&ctx.currentGroupPrimaryDirToParty,&ctx.currentGroupSecondaryDirToParty)) return 0;
    active.groupThingIndex=0; active.cells=0xff; active.directions=2;
    active.homeMapX=active.homeMapY=active.priorMapX=active.priorMapY=1;
    f->world.masterRng=rng;
    ctx.distanceToVisibleParty=F0890f_ORCH_GetActiveGroupVisibleDistance_Compat(&f->world,&ctx,&active);
    rng=f->world.masterRng; f->world.masterRng=saved;
    if(!F0810_DM1_GROUP_DispatchBehavior_Compat(&ctx,&active,&rng,&behavior) ||
       behavior.actionKind!=DM1_ACTION_ATTACK || behavior.attackIsProjectile) return 0;
    cell=(F0732_COMBAT_RngRandom_Compat(&rng,2)+ctx.currentGroupPrimaryDirToParty)&3;
    if(F0286_CHAMPION_GetTargetChampionIndex_Compat(&f->world.party,1,1,(unsigned)cell,&rng)!=0) return 0;
    if(!F0888_ORCH_GetCreatureSnapshot_Compat(&f->world,0,0,2,&attacker)) return 0;
    if(attacker.attackType!=COMBAT_ATTACK_SHARP || ctx.creatureInfo.poisonAttack<=0) return 0;
    defender.championIndex=0; defender.currentHealth=500;
    defender.dexterity=defender.statisticVitality=defender.statisticAntifire=
        defender.statisticAntimagic=defender.statisticWisdom=50;
    defender.skillLevelParry=F0888_ORCH_GetChampionF0303SkillLevel_Compat(&f->world,0,DM1_SKILL_IDX_PARRY);
    /* PROJEXPL.C F0230 wakes through F0314 before PARRY/snapshot. */
    defender.isResting=0;
    attacker.poisonAttack=0;
    if(!F0736_COMBAT_ResolveCreatureMelee_Compat(&attacker,&defender,&rng,&combat) || combat.damageApplied<=0) return 0;
    *damage=combat.damageApplied;
    /* F0736's legacy prefix stops before CHAMPION.C:1900-1907.
     * Native F0230 must complete that wound loop BEFORE its poison coin;
     * selected AllowedWounds are not themselves realized pending wounds. */
    if(!F0739c_COMBAT_SelectChampionWoundsF0321ForSourceRng_Compat(combat.damageApplied,
        combat.woundMaskAdded,&defender,&rng,wounds,&calls)) return 0;
    coin=F0732_COMBAT_RngRandom_Compat(&rng,2);
    if(!coin || !F0734_COMBAT_GetStatisticAdjustedAttackForSource_Compat(50,50,
        ctx.creatureInfo.poisonAttack,0,&adjusted) || adjusted<=0) return 0;
    *poison=adjusted;
    if(!F0179_DM1_GROUP_GetCreatureAspectUpdateTime_Compat(&active,&f->group,&ctx.creatureInfo,
        0,1,100,&rng,&aspect) || !aspect.valid) return 0;
    *finalSeed=rng.seed;
    return 1;
}

static int test_native_worm_bite(void)
{
    static Fixture f;
    struct TimelineEvent_Compat ev;
    struct TimelineEvent_Compat hurtSound;
    struct TickResult_Compat result;
    int damage=0,wounds=0,poison=0,events=0,ok=1,pendingBeforeApply=0;
    int c20Queued=0,earlyHurtSounds=0,delayedHurtSounds=0;
    uint32_t seed,finalSeed=0; int nativePriority=-1;
    const int hurtSemantic=DM1_AtariSoundReceipt(9,&nativePriority);
    if(!setup(&f)) return expect(0,"real raw Worm C04 is admitted through F0195");
    f.world.partyIsResting=f.world.lifecycle.rest.isResting=1;
    /* Select a deterministic source-oracle positive poison coin BEFORE
     * executing any engine transaction; no runtime result selects a case. */
    for(seed=1;seed<=64;++seed) if(bite_oracle(&f,seed,&damage,&wounds,&poison,&finalSeed)) break;
    if(seed>64) return expect(0,"bounded source oracle supplies a real positive Worm bite");
    f.world.masterRng.seed=seed;
    memset(&ev,0,sizeof(ev)); ev.kind=TIMELINE_EVENT_CREATURE_REACTION;
    ev.fireAtTick=100; ev.mapX=ev.mapY=1; ev.aux0=0; ev.aux1=15;
    ev.aux2=DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0; ev.aux4=0x100;
    if(!F0721_TIMELINE_Schedule_Compat(&f.world.timeline,&ev)) return 0;
    memset(&result,0,sizeof(result));
    (void)F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result);
    ok &= expect(f.world.dm1RuntimeEventCount>0 && f.world.pendingChampionCombat[0].damageApplied>0,
                 "actual authenticated C38 publishes and stages a positive Worm melee hit");
    ok &= expect(!f.world.partyIsResting && !f.world.lifecycle.rest.isResting,
                 "actual F0230 wakes before its defender snapshot");
    ok &= expect(f.world.masterRng.seed==finalSeed,"Worm bite retains exact source prefix/poison coin/F0179 RNG");
    ok &= expect(f.world.pendingChampionCombat[0].woundMaskAdded==wounds,
                 "native F0321 stages only realized wounds before the F0230 poison coin");
    ok &= expect(f.world.party.champions[0].hp.current==500 &&
                 f.world.pendingChampionCombat[0].damageApplied==damage+(poison>>6?poison>>6:1),
                 "F0322 stages its initial RNG-free normal hit beside melee before F0320");
    for(int i=0;i<f.world.timeline.count;++i) {
        const struct TimelineEvent_Compat* p=&f.world.timeline.events[i];
        if(p->kind==TIMELINE_EVENT_STATUS_TIMEOUT && p->aux0==DM1_EVENT_POISON_CHAMPION &&
           p->aux2==DM1_EVENT_POISON_CHAMPION && p->aux4==0 && p->aux1==poison-1 &&
           p->fireAtTick==136 && p->mapIndex==0) ++events;
    }
    ok &= expect(events==1 && f.world.lifecycle.champions[0].poisonEventCount==1,
                 "Worm poison creates one authentic native C75 Attack-1 at T+36 and its count");
    memset(&hurtSound,0,sizeof(hurtSound));
    for(int i=0;i<f.world.timeline.count;++i) {
        const struct TimelineEvent_Compat* p=&f.world.timeline.events[i];
        if(p->kind==TIMELINE_EVENT_PLAY_SOUND && p->aux0==hurtSemantic &&
           p->aux1==9 && p->aux2==DM1_EVENT_PLAY_SOUND &&
           p->aux3==DM1_ATARI_C20_RECEIPT && p->aux4==nativePriority &&
           p->mapIndex==f.world.partyMapIndex && p->mapX==f.world.party.mapX &&
           p->mapY==f.world.party.mapY &&
           p->fireAtTick==f.world.gameTick+1u) {
            hurtSound=*p;
            c20Queued++;
        }
    }
    for(int i=0;i<result.emissionCount;++i) {
        const struct TickEmission_Compat* p=&result.emissions[i];
        if(p->kind==EMIT_SOUND_REQUEST && p->payload[0]==hurtSemantic)
            earlyHurtSounds++;
    }
    ok &= expect(c20Queued==1 && earlyHurtSounds==0,
                 "F0230 queues exactly one source-priority C20 at T+1 without an immediate champion hurt sound");
    pendingBeforeApply=f.world.pendingChampionCombat[0].damageApplied;
    F0889_ORCH_ApplyPendingDamage_Compat(&f.world,&result);
    {
        int silentDamage=0, audibleDamage=0;
        for(int i=0;i<result.emissionCount;++i) {
            if(result.emissions[i].kind==EMIT_CHAMPION_DAMAGED_SILENT)
                ++silentDamage;
            if(result.emissions[i].kind==EMIT_CHAMPION_DAMAGED)
                ++audibleDamage;
        }
        ok &= expect(silentDamage==1 && audibleDamage==0,
                     "F0889 publishes the melee damage overlay without duplicating F0230 C20 audio");
    }
    f.world.gameTick=hurtSound.fireAtTick;
    memset(&result,0,sizeof(result));
    (void)F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result);
    for(int i=0;i<result.emissionCount;++i) {
        const struct TickEmission_Compat* p=&result.emissions[i];
        if(p->kind==EMIT_SOUND_REQUEST && p->payload[0]==hurtSemantic &&
           p->payload[1]==f.world.party.mapX && p->payload[2]==f.world.party.mapY &&
           p->payload[3]==f.world.partyMapIndex)
            delayedHurtSounds++;
    }
    ok &= expect(delayedHurtSounds==1,
                 "due native C20 dispatches the matching champion hurt sound exactly once");
    printf("Worm source seed=%u melee=%d adjustedPoison=%d pending=%d C75=%d\n",
        seed,damage,poison,pendingBeforeApply,events);
    return ok;
}

static int test_native_c75(int attack,int overdue,int twoChains)
{
    static Fixture f;
    struct TimelineEvent_Compat ev;
    struct TickResult_Compat result;
    int count=twoChains?2:1,damage=(attack>>6?attack>>6:1)*count;
    int expectedCount=attack>1?count:0,queued=0,ok=1;
    uint32_t before;
    if(!setup(&f)) return 0;
    f.world.timeline.count=0; f.world.party.mapIndex=f.world.partyMapIndex=1;
    f.world.gameTick=overdue?105:100;
    f.world.partyIsResting=f.world.lifecycle.rest.isResting=1;
    f.world.lifecycle.champions[0].poisonEventCount=(uint8_t)count;
    memset(&ev,0,sizeof(ev)); ev.kind=TIMELINE_EVENT_STATUS_TIMEOUT; ev.fireAtTick=100;
    ev.aux0=ev.aux2=DM1_EVENT_POISON_CHAMPION; ev.aux1=attack;
    for(int i=0;i<count;++i) if(!F0721_TIMELINE_Schedule_Compat(&f.world.timeline,&ev)) return 0;
    before=f.world.masterRng.seed; memset(&result,0,sizeof(result));
    (void)F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result);
    ok &= expect(f.world.party.champions[0].hp.current==500 &&
                 f.world.pendingChampionCombat[0].damageApplied==damage,
                 "C75 uses F0321 pending normal damage without an early HP write");
    ok &= expect(f.world.masterRng.seed==before && f.world.partyIsResting && f.world.lifecycle.rest.isResting,
                 "normal poison ticks consume no RNG and never wake the sleeping party");
    for(int i=0;i<f.world.timeline.count;++i) {
        const struct TimelineEvent_Compat* p=&f.world.timeline.events[i];
        if(p->kind==TIMELINE_EVENT_STATUS_TIMEOUT && p->aux0==DM1_EVENT_POISON_CHAMPION &&
           p->aux2==DM1_EVENT_POISON_CHAMPION && p->aux4==0 && p->aux1==attack-1 &&
           p->fireAtTick==f.world.gameTick+36 && p->mapIndex==1) ++queued;
    }
    ok &= expect(queued==expectedCount && f.world.lifecycle.champions[0].poisonEventCount==expectedCount,
                 "each source C75 chain predecrements/requeues independently at actual T+36 on current map");
    F0889_ORCH_ApplyPendingDamage_Compat(&f.world,&result);
    ok &= expect(f.world.party.champions[0].hp.current==500-damage,
                 "F0320 alone commits the accumulated poison hits");
    return ok;
}

static int unused_damage_owner(void* context,int attack,int wounds,int type,
    struct RngState_Compat* rng,DM1ChampionDamageResult_Compat* out)
{
    (void)context; (void)attack; (void)wounds; (void)type; (void)rng; (void)out;
    return 0;
}

static int test_zero_attack_word_wrap(void)
{
    static Fixture f;
    struct TickResult_Compat result;
    uint32_t seed;
    if(!setup(&f)) return 0;
    seed=f.world.masterRng.seed;
    memset(&result,0,sizeof(result));
    return expect(F0322_ORCH_PoisonChampionWithContext_Compat(
        &f.world,0,0,&result,NULL) &&
        f.world.pendingChampionCombat[0].damageApplied==1 &&
        f.world.party.champions[0].hp.current==500 &&
        f.world.timeline.count==1 &&
        f.world.timeline.events[0].aux1==65535 &&
        f.world.timeline.events[0].fireAtTick==136 &&
        f.world.lifecycle.champions[0].poisonEventCount==1 &&
        f.world.party.champions[0].poisonDose==1 &&
        f.world.masterRng.seed==seed,
        "accepted zero poison stages one damage and wraps unsigned remaining attack to 65535");
}

static int test_source_postlude_boundaries(void)
{
    struct RngState_Compat rng={1},oracle={1};
    struct CombatResult_Compat combat;
    struct CombatantChampionSnapshot_Compat defender;
    DM1CreatureMeleePostlude_Compat postlude={1,123};
    int wounds=99,calls=0,ok=1;
    memset(&defender,0,sizeof(defender)); defender.statisticVitality=50;
    (void)F0732_COMBAT_RngRandom_Compat(&oracle,128);
    ok &= expect(F0739c_COMBAT_SelectChampionWoundsF0321ForSourceRng_Compat(
        1,0,&defender,&rng,&wounds,&calls) && wounds==0 && calls==1 && rng.seed==oracle.seed,
        "native nonnormal F0321 draws vitality even when AllowedWounds is zero");
    oracle=rng; memset(&combat,0,sizeof(combat)); combat.poisonAttackPending=77;
    ok &= expect(!F0736_COMBAT_ResolveCreatureMeleeForSource_Compat(
        NULL,&defender,&rng,&combat,NULL,NULL,&postlude) &&
        !postlude.poisonTriggered && !postlude.adjustedPoisonAttack &&
        !combat.poisonAttackPending && rng.seed==oracle.seed,
        "missing native damage owner rejects and clears stale poison postlude without RNG");
    postlude.poisonTriggered=1; postlude.adjustedPoisonAttack=123;
    ok &= expect(!F0736_COMBAT_ResolveCreatureMeleeForSource_Compat(
        NULL,&defender,&rng,&combat,unused_damage_owner,NULL,&postlude) &&
        !postlude.poisonTriggered && !postlude.adjustedPoisonAttack && rng.seed==oracle.seed,
        "rejected source attack cannot retain a previous accepted poison transaction");
    return ok;
}

/* Genuine native backend extensions. Existing compact cases below retain
 * their original source contracts. No old-baseline linked/additive-API claim. */
static int c75_cold_native(Fixture *f,int capacity)
{
    memset(f,0,sizeof(*f));
    f->dungeon.loaded=f->dungeon.tilesLoaded=1;f->dungeon.header.mapCount=2;
    f->dungeon.maps=f->maps;f->dungeon.tiles=f->tiles;
    f->dungeon.columnsCumulativeSquareFirstThingCount=f->columns;
    f->dungeon.dungeonColumnCount=6;
    for(int m=0;m<2;m++){
        f->maps[m].width=f->maps[m].height=3;f->maps[m].difficulty=1;
        memset(f->squares[m],DUNGEON_ELEMENT_CORRIDOR<<5,9);
        f->tiles[m].squareData=f->squares[m];f->tiles[m].squareCount=9;
    }
    f->things.loaded=1;f->things.squareFirstThings=f->heads;
    f->world.dungeon=&f->dungeon;f->world.things=&f->things;
    f->world.gameTick=100;f->world.newPartyMapIndex=-1;
    f->world.party.mapX=f->world.party.mapY=1;
    f->world.party.championCount=2;f->world.masterRng.seed=2;
    for(int hero=0;hero<CHAMPION_MAX_PARTY;hero++){
        struct ChampionState_Compat *h=&f->world.party.champions[hero];
        F0600_CHAMPION_InitEmpty_Compat(h);
        if(hero>=2)continue;
        h->present=1;h->cell=(unsigned char)hero;
        h->hp.current=h->hp.maximum=500;
        h->stamina.current=h->stamina.maximum=500;
        for(int stat=0;stat<CHAMPION_ATTR_COUNT;stat++)h->attributes[stat]=50;
    }
    return F0859_LIFECYCLE_Init_Compat(&f->world.lifecycle,&f->world.party)&&
        F0730_TIMELINE_InitNativePC34_Compat(&f->world.timeline,100,capacity);
}
static int c75_sources_equal(const struct DM1_Event_V1 *a,const struct DM1_Event_V1 *b)
{
    return a->map_time==b->map_time&&a->type==b->type&&a->priority==b->priority&&
        a->b_mapX==b->b_mapX&&a->b_mapY==b->b_mapY&&
        a->c_cell==b->c_cell&&a->c_effect==b->c_effect;
}
static int c75_find(Fixture *f,int hero,int *physical,struct DM1_Event_V1 *source,
    struct TimelineEvent_Compat *payload)
{
    int count=0,slot;
    struct DM1_Event_V1 s;struct TimelineEvent_Compat e;
    if(!F0729a_TIMELINE_ValidateNativePC34_Compat(&f->world.timeline))return -1;
    for(int first=0;F0732_TIMELINE_NativeNextSlot_Compat(&f->world.timeline,first,&slot,&s,&e);first=slot+1){
        if(s.type!=DM1_EVENT_POISON_CHAMPION)continue;
        if(!DM1_PC34_C75BindingMatches(&s,&e))return -1;
        if(s.priority!=hero)continue;
        if(physical)*physical=slot;
        if(source)*source=s;
        if(payload)*payload=e;
        count++;
    }
    return count;
}
static int c75_future(Fixture *f,int ordinal)
{
    struct TimelineEvent_Compat e={0};struct DM1_Event_V1 s;int physical;
    e.kind=TIMELINE_EVENT_SQUARE_STATE;e.fireAtTick=1000u+(unsigned)ordinal;
    e.mapX=ordinal&1;e.mapY=2;e.aux0=DM1_EVENT_CORRIDOR;e.aux1=DM1_EFFECT_SET;
    return DM1_PC34_DoorSquare_PackNew(&e,&s)&&
        F0733_TIMELINE_NativeSchedule_Compat(&f->world.timeline,&s,&e,&physical);
}
static int test_actual_native_c75_lifetime(void)
{
    static Fixture f;struct TickResult_Compat r={0};
    struct DM1_Event_V1 s;struct TimelineEvent_Compat e;uint32_t seed;
    if(!c75_cold_native(&f,8))return 0;
    seed=f.world.masterRng.seed;
#define NATIVE_C75(c) do{if(!expect((c),"actual native C75 lifetime line")){fprintf(stderr,"line%d\n",__LINE__);return 0;}}while(0)
    NATIVE_C75(F0322_ORCH_PoisonChampionWithContext_Compat(&f.world,1,3,&r,NULL));
    NATIVE_C75(c75_find(&f,1,NULL,&s,&e)==1&&s.priority==1&&s.type==75&&
        s.map_time==DM1_MAP_TIME_MAKE(0,136)&&s.b_mapX==2&&!s.b_mapY&&
        !s.c_cell&&!s.c_effect&&e.aux1==2&&e.aux4==1);
    NATIVE_C75(f.world.pendingChampionCombat[1].damageApplied==1&&
        f.world.lifecycle.champions[1].poisonEventCount==1&&f.world.party.champions[1].poisonDose==1);
    /* Real map handoff, not an edited queued map or retimed poison event. */
    NATIVE_C75(F0003_WORLD_TransitionPartyMapWithResult_Compat(&f.world,1,&r)&&f.world.partyMapIndex==1);
    NATIVE_C75(F0724_TIMELINE_Tick_Compat(&f.world.timeline,36));f.world.gameTick=136;
    NATIVE_C75(F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&r)==1&&!f.world.pc34NativeTimelineFault);
    NATIVE_C75(c75_find(&f,1,NULL,&s,&e)==1&&s.map_time==DM1_MAP_TIME_MAKE(1,172)&&
        s.b_mapX==1&&!s.b_mapY&&f.world.lifecycle.champions[1].poisonEventCount==1&&
        f.world.pendingChampionCombat[1].damageApplied==2);
    NATIVE_C75(F0724_TIMELINE_Tick_Compat(&f.world.timeline,36));f.world.gameTick=172;
    NATIVE_C75(F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&r)==1&&
        !f.world.timeline.count&&!f.world.lifecycle.champions[1].poisonEventCount&&
        !f.world.party.champions[1].poisonDose&&f.world.pendingChampionCombat[1].damageApplied==3&&
        f.world.masterRng.seed==seed);
    puts("PASS actual native C75 Priority/B16, pop/counter and current-map continuation");
#undef NATIVE_C75
    return 1;
}
static int test_actual_native_c75_boundaries(void)
{
    static Fixture f,before;struct TickResult_Compat r={0};
    struct DM1_Event_V1 s;struct TimelineEvent_Compat e;
    DM1RuntimeContext_Compat context={0};context.leaderHandThing=THING_NONE;
    if(!c75_cold_native(&f,2)||!c75_future(&f,0)||!c75_future(&f,1))return 0;
    context.candidateChampionOrdinal=1;before=f;
    if(!expect(F0322_ORCH_PoisonChampionWithContext_Compat(&f.world,-1,0,&r,NULL)&&
        F0322_ORCH_PoisonChampionWithContext_Compat(&f.world,0,0,&r,&context)&&
        !memcmp(&before,&f,sizeof(f)),"NONE/candidate reject before full-pool damage/count"))return 0;
    if(!expect(F0322_ORCH_PoisonChampionWithContext_Compat(&f.world,0,1,&r,NULL)&&
        f.world.pendingChampionCombat[0].damageApplied==1&&!f.world.pc34NativeTimelineFault&&
        !f.world.lifecycle.champions[0].poisonEventCount&&f.world.timeline.count==2,
        "Attack1 damages successfully even when native pool is full"))return 0;
    if(!c75_cold_native(&f,2))return 0;
    if(!expect(F0322_ORCH_PoisonChampionWithContext_Compat(&f.world,0,0,&r,NULL)&&
        c75_find(&f,0,NULL,&s,&e)==1&&s.b_mapX==255&&s.b_mapY==255&&e.aux1==65535&&
        f.world.pendingChampionCombat[0].damageApplied==1,
        "Attack0 wraps unsigned16 and publishes actual B.Attackffff"))return 0;
    if(!c75_cold_native(&f,2))return 0;
    f.world.party.champions[0].hp.current=0; /* Declared dead input before producer. */
    if(!expect(F0322_ORCH_PoisonChampionWithContext_Compat(&f.world,0,2,&r,NULL)&&
        !f.world.pendingChampionCombat[0].damageApplied&&c75_find(&f,0,NULL,&s,&e)==1&&
        f.world.lifecycle.champions[0].poisonEventCount==1&&s.b_mapX==1,
        "F0321 dead guard does not invent an F0322 chain guard"))return 0;
    puts("PASS native C75 Attack1/full-pool, Attack0, dead and NONE/candidate boundaries");return 1;
}
static int test_actual_native_c75_full_prefix(void)
{
    static Fixture f;
    struct TickResult_Compat r={0};struct DM1_Event_V1 s[2],actual;
    struct TimelineEvent_Compat e[2],payload;
    if(!c75_cold_native(&f,2)||!c75_future(&f,0)||!c75_future(&f,1))return 0;
    for(int i=0;i<2;i++)if(!F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,i,&s[i],&e[i]))return 0;
    if(!expect(!F0322_ORCH_PoisonChampionWithContext_Compat(&f.world,0,128,&r,NULL)&&
        f.world.pc34NativeTimelineFault&&f.world.pendingChampionCombat[0].damageApplied==2&&
        f.world.lifecycle.champions[0].poisonEventCount==1&&f.world.party.champions[0].poisonDose==1&&
        f.world.timeline.count==2,"full-pool terminal cut retains NORMAL damage and preincrement prefix"))return 0;
    for(int i=0;i<2;i++)if(!expect(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,i,&actual,&payload)&&
        c75_sources_equal(&s[i],&actual)&&!memcmp(&e[i],&payload,sizeof(payload)),"unrelated full-pool physical owners unchanged"))return 0;
    if(!c75_cold_native(&f,256))return 0;
    for(int i=0;i<255;i++)if(!F0322_ORCH_PoisonChampionWithContext_Compat(&f.world,0,2,&r,NULL))return 0;
    if(!expect(f.world.lifecycle.champions[0].poisonEventCount==255&&c75_find(&f,0,NULL,NULL,NULL)==255&&
        c75_future(&f,0),"255 independent genuine chains precede full-pool byte wrap"))return 0;
    if(!expect(!F0322_ORCH_PoisonChampionWithContext_Compat(&f.world,0,128,&r,NULL)&&
        f.world.pc34NativeTimelineFault&&!f.world.lifecycle.champions[0].poisonEventCount&&
        !f.world.party.champions[0].poisonDose&&f.world.pendingChampionCombat[0].damageApplied==257&&
        f.world.timeline.count==256&&c75_find(&f,0,NULL,NULL,NULL)==255,
        "source uint8 counter wraps before fatal AddEvent; no manufactured chain or counter cap"))return 0;
    puts("PASS native C75 full-pool committed damage/counter prefix and byte wrap");return 1;
}
static int test_actual_native_c75_bad_binding(void)
{
    static Fixture f;struct TickResult_Compat r={0};int slot=-1;
    if(!c75_cold_native(&f,2)||!F0322_ORCH_PoisonChampionWithContext_Compat(&f.world,0,3,&r,NULL)||
       c75_find(&f,0,&slot,NULL,NULL)!=1)return 0;
    /* Deliberately corrupt one admitted sidecar as negative input only. */
    f.world.timeline.events[slot].aux1++;
    if(!expect(F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&r)==-1&&
        f.world.pc34NativeTimelineFault&&f.world.timeline.count==1&&
        f.world.lifecycle.champions[0].poisonEventCount==1&&
        f.world.pendingChampionCombat[0].damageApplied==1,
        "owned B.Attack mismatch is rejected before counter/dispatch mutation"))return 0;
    puts("PASS native C75 malformed owned binding fails before dispatch");return 1;
}

int main(void)
{
    if(!test_actual_native_c75_lifetime()||!test_actual_native_c75_boundaries()||
       !test_actual_native_c75_full_prefix()||!test_actual_native_c75_bad_binding())return 1;
    int ok=test_native_worm_bite();
    ok &= test_native_c75(128,0,0);
    ok &= test_native_c75(64,1,1);
    ok &= test_native_c75(1,0,0);
    ok &= test_zero_attack_word_wrap();
    ok &= test_source_postlude_boundaries();
    return ok?0:1;
}
