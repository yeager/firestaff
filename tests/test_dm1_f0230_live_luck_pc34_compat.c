/* Focused English F0230 Luck. Genuine C37->C38 World owner plus public
 * source-API fixed vectors. No seed search, engine expected-value planner,
 * post-admission repair or wholephase-original-RNG claim. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_v1_skill_experience_pc34_compat.h"
#include "memory_combat_pc34_compat.h"
#include <stdint.h>
static ResidentTpFixture f;
struct Literal {uint32_t seed;int calls;};
static unsigned random_literal(struct Literal* o,unsigned n)
{
    o->seed=o->seed*UINT32_C(0xBB40E62D)+UINT32_C(11);++o->calls;
    return ((o->seed>>8)&65535u)%n;
}
static int source_luck(struct Literal* o,int current,int minimum,int maximum,int* lucky)
{
    *lucky=0;
    if(random_literal(o,2)&&random_literal(o,100)>60u){*lucky=1;return current;}
    *lucky=current>0&&random_literal(o,((unsigned)current&255u)<<1)>60u;
    int v=current+(*lucky?-2:2);
    return v<minimum?minimum:v>maximum?maximum:v; /* BASE.C1661-1673 */
}
static int damageCalls;
static int unused_damage(void* owner,int attack,int wounds,int attackType,
    struct RngState_Compat* rng,DM1ChampionDamageResult_Compat* out)
{
    (void)owner;(void)attack;(void)wounds;(void)attackType;(void)rng;
    ++damageCalls;memset(out,0,sizeof(*out));return 1;
}
static void snapshots(struct CombatantCreatureSnapshot_Compat* a,
    struct CombatantChampionSnapshot_Compat* d,int current,int minimum,int maximum)
{
    memset(a,0,sizeof(*a));memset(d,0,sizeof(*d));
    a->attackType=COMBAT_ATTACK_NORMAL;
    d->championIndex=0;d->currentHealth=100;d->dexterity=40;
    d->skillLevelParry=16; /* Source low-attack miss stops before F0321. */
    d->statisticLuck=current;d->statisticLuckMin=minimum;d->statisticLuckMax=maximum;
    damageCalls=0;
}
static int api_bounds(void)
{
    static const int cases[4][4]={{0,0,0,0},{-5,-10,50,-3},{0,3,50,3},{0,5,-5,5}};
    for(int i=0;i<4;++i){
        struct CombatantCreatureSnapshot_Compat a;struct CombatantChampionSnapshot_Compat d;
        struct CombatResult_Compat out;DM1CreatureMeleePostlude_Compat post;
        DM1F0230DexteritySourceInputPc34_Compat source={40,0,100,0};struct RngState_Compat rng={2};
        snapshots(&a,&d,cases[i][0],cases[i][1],cases[i][2]);
        /* Fixed seed2: F0311 three, threshold4 -> WORD65524, Luckcoin1,
         * percent33 -> no early escape, nonpositive Current skips range.
         * Then wound16/attack16/low-attack2=1 exits MISS: nine draws. */
        RT_CHECK(F0736_COMBAT_ResolveCreatureMeleeForI34ESource_Compat(
            &a,&d,&rng,&out,unused_damage,NULL,&post,&source));
        RT_CHECK(d.statisticLuck==cases[i][3]&&out.rawAttackRoll==4&&out.rngCallCount==9&&
            rng.seed==UINT32_C(0x688c334d)&&!damageCalls&&!out.hitLanded&&!out.damageApplied);
    }
    return 1;
}
static int api_positive_early_skip_and_legacy(void)
{
    struct CombatantCreatureSnapshot_Compat a;struct CombatantChampionSnapshot_Compat d;
    struct CombatResult_Compat out;DM1CreatureMeleePostlude_Compat post;
    DM1F0230DexteritySourceInputPc34_Compat source={40,0,100,0};struct RngState_Compat rng={2};
    snapshots(&a,&d,120,10,120);
    RT_CHECK(F0736_COMBAT_ResolveCreatureMeleeForI34ESource_Compat(
        &a,&d,&rng,&out,unused_damage,NULL,&post,&source));
    /* Seed2 positive range240 gives175>60: exact seven calls. */
    RT_CHECK(d.statisticLuck==118&&out.rngCallCount==7&&rng.seed==UINT32_C(0x5b253fdb)&&
        !damageCalls&&!out.hitLanded&&!out.damageApplied);
    snapshots(&a,&d,-5,-10,50);rng.seed=0;a.dexterity=21;
    RT_CHECK(F0736_COMBAT_ResolveCreatureMeleeForI34ESource_Compat(
        &a,&d,&rng,&out,unused_damage,NULL,&post,&source));
    /* Source DEX20<threshold21; coin1/percent76 returns Lucky without
     * touching signed Current. No range sample and no damage work. */
    RT_CHECK(d.statisticLuck==-5&&out.rngCallCount==6&&rng.seed==UINT32_C(0x05eef81e)&&
        !damageCalls&&!out.hitLanded&&!out.damageApplied);
    snapshots(&a,&d,-5,-10,50);rng.seed=UINT32_MAX;a.dexterity=255;source.maximumLoad=0;
    RT_CHECK(F0736_COMBAT_ResolveCreatureMeleeForI34ESource_Compat(
        &a,&d,&rng,&out,unused_damage,NULL,&post,&source));
    RT_CHECK(d.statisticLuck==-5&&out.rngCallCount==3&&rng.seed==UINT32_C(0x24404908)&&
        !damageCalls&&!out.hitLanded&&!out.damageApplied); /* F0311/Luck skipped. */
    snapshots(&a,&d,-5,-10,50);rng.seed=2;
    RT_CHECK(F0736_COMBAT_ResolveCreatureMeleeForSource_Compat(
        &a,&d,&rng,&out,unused_damage,NULL,&post));
    RT_CHECK(d.statisticLuck==-5&&out.rngCallCount==2&&rng.seed==UINT32_C(0x52b3abcc)&&
        !damageCalls&&!out.hitLanded&&!out.damageApplied); /* Old unbound API. */
    snapshots(&a,&d,-5,-10,50);rng.seed=2;a.dexterity=80;d.dexterity=0;
    RT_CHECK(F0736_COMBAT_ResolveCreatureMeleeForSource_Compat(
        &a,&d,&rng,&out,unused_damage,NULL,&post));
    /* Unbound F0308 arm: roll32=12, coin1,percent50,
     * -5+2=-3 within [-10,50], then wound/attack5/lowmiss1. */
    RT_CHECK(d.statisticLuck==-3&&out.rawAttackRoll==12&&out.rngCallCount==6&&
        rng.seed==UINT32_C(0x6a917110)&&!damageCalls&&!out.hitLanded&&!out.damageApplied);
    return 1;
}
static int source_phase(DM1RuntimeContext_Compat* context)
{
    struct TickInput_Compat input={0};struct TickResult_Compat result={0};input.command=CMD_NONE;
    RT_CHECK(F0884_ORCH_ApplySourceFrameCommand_Compat(&f.world,&input,&result)==ORCH_OK);
    RT_CHECK(F0884_ORCH_EndSourceInputPhaseWithContext_Compat(&f.world,&result,NULL,NULL,NULL,context)==ORCH_OK);
    return 1;
}
static int genuine_c38(uint32_t coldSeed,int current,int minimum,int maximum,int expected)
{
    struct TickResult_Compat result={0};DM1RuntimeContext_Compat context={0};
    struct DM1_Event_V1 source={0};struct TimelineEvent_Compat payload={0};int physical=-1,c38=0;
    RT_CHECK(rt_init(&f,0));
    f.things.teleporterCount=f.things.thingCounts[1]=f.dungeon.header.thingCounts[1]=0;
    f.heads[0]=4<<10;f.squares[0][4]=(DUNGEON_ELEMENT_CORRIDOR<<5)|DUNGEON_SQUARE_MASK_THING_LIST;
    f.groups[0].creatureType=12;f.groups[0].count=0;f.groups[0].cells=255;
    f.groups[0].direction=DIR_NORTH;f.maps[0].allowedCreatureTypes[0]=12;f.maps[0].difficulty=1;rt_group_raw(&f,0);
    f.world.party.mapX=1;f.world.party.mapY=0;f.world.party.championCount=1;
    struct ChampionState_Compat* hero=&f.world.party.champions[0];hero->present=1;hero->cell=0;
    hero->hp.current=hero->hp.maximum=200;hero->stamina.current=hero->stamina.maximum=400;
    hero->food=hero->water=1500;hero->load=0;
    for(int n=0;n<CHAMPION_ATTR_COUNT;++n)hero->attributes[n]=hero->attributeMaximums[n]=30;
    hero->attributes[CHAMPION_ATTR_DEXTERITY]=hero->attributeMaximums[CHAMPION_ATTR_DEXTERITY]=0;
    RT_CHECK(F0859_LIFECYCLE_Init_Compat(&f.world.lifecycle,&f.world.party));
    f.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT]=(uint8_t)current;
    f.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MINIMUM]=(uint8_t)minimum;
    f.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MAXIMUM]=(uint8_t)maximum;
    f.world.masterRng.seed=coldSeed;context.leaderHandThing=THING_NONE;context.f0230I34EProgramAdmitted=1;
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline,100,32));
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world,&result)==1);
    RT_CHECK(source_phase(&context)&&source_phase(&context));
    RT_CHECK(f.world.gameTick==102&&f.groups[0].behavior==DM1_BEHAVIOR_ATTACK&&
        f.rawGroups[5]==0&&f.world.creatureAI[0].groupCells==255);
    for(int first=0;F0732_TIMELINE_NativeNextSlot_Compat(&f.world.timeline,first,&physical,&source,&payload);first=physical+1)
        if(source.type==38){RT_CHECK(source.map_time==DM1_MAP_TIME_MAKE(0,102)&&
            source.priority==248&&payload.aux0==0&&payload.aux1==12);++c38;}
    RT_CHECK(c38==1);
    struct Literal model={coldSeed,0};for(int n=0;n<11;++n)random_literal(&model,1);
    RT_CHECK(model.seed==f.world.masterRng.seed);
    /* GROUP.C:2360 draws one word for a lone creature's cell before the
     * attack; bits 6-7 set leave it centered. Then GROUP2415-2423: attack
     * roll/centered target and F0286 direction. Continuation is AFTER F0230
     * and F0179. */
    random_literal(&model,2);RT_CHECK(random_literal(&model,65536)&0xc0);random_literal(&model,16);
    random_literal(&model,2);random_literal(&model,2);
    int dex=(int)random_literal(&model,8);dex=dex<2?2:dex;
    int high=100-(int)random_literal(&model,8),low=1+(int)random_literal(&model,8);
    dex>>=1;dex=dex<low?low:dex>high?high:dex;
    unsigned roll=random_literal(&model,32);RT_CHECK(dex<(int)(roll+80+2-16));
    int lucky=0;int finalLuck=source_luck(&model,current,minimum,maximum,&lucky);
    RT_CHECK(finalLuck==expected); /* Literal expected values, never runtime fitting. */
    uint64_t cursor=f.world.dm1RuntimeEventSequence,dropped=0;
    int32_t parryBefore=f.world.lifecycle.champions[0].skills20[DM1_SKILL_IDX_PARRY].experience;
    RT_CHECK(source_phase(&context));
    fprintf(stderr,"F0230_LIVE_LUCK input%d min%d max%d actual%d expected%d lucky%d fault%d\n",
        current,minimum,maximum,(int)f.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT],
        expected,lucky,f.world.pc34NativeTimelineFault);
    RT_CHECK(!f.world.pc34NativeTimelineFault&&f.world.gameTick==103&&f.world.timeline.nowTick==103&&
        f.world.lifecycle.lastCreatureAttackTime==102);
    RT_CHECK(f.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT]==(uint8_t)expected&&
        f.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MINIMUM]==(uint8_t)minimum&&
        f.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MAXIMUM]==(uint8_t)maximum);
    RT_CHECK(f.world.lifecycle.champions[0].skills20[DM1_SKILL_IDX_PARRY].experience>parryBefore&&
        !f.world.partyIsResting&&!f.world.lifecycle.rest.isResting);
    DM1RuntimeEventReceipt_Compat receipts[8];size_t count=DM1_RuntimeEventReceiptsSince_Compat(&f.world,&cursor,receipts,8,&dropped);
    int attacks=0;RT_CHECK(!dropped&&count<8);
    for(size_t n=0;n<count;++n)if(receipts[n].kind==DM1_RUNTIME_EVENT_CREATURE_ATTACK){
        RT_CHECK(receipts[n].gameTick==102&&receipts[n].groupIndex==0&&receipts[n].creatureIndex==0&&
            receipts[n].creatureType==12&&receipts[n].championIndex==0&&receipts[n].damage>=0&&
            receipts[n].hpBefore==200&&hero->hp.current==200-receipts[n].damage&&hero->hp.current>0);++attacks;}
    RT_CHECK(attacks==1&&rt_group_owners(&f,0,1,1)==1&&rt_ai_owners(&f)==1&&
        f.rawGroups[5]==0&&f.groups[0].health[0]==100&&f.groups[0].cells==255&&
        f.world.creatureAI[0].groupCells==255&&F0729a_TIMELINE_ValidateNativePC34_Compat(&f.world.timeline));
    if(lucky){
        /* No F0230 damage work in this literal positive-Luck escape. Five
         * F0179 samples remain; only THEN consume continuation2. */
        random_literal(&model,2);random_literal(&model,2);random_literal(&model,1);
        random_literal(&model,2);random_literal(&model,2);
        random_literal(&model,2); /* Source F0209 continuation, last. */
        RT_CHECK(hero->hp.current==200&&f.world.masterRng.seed==model.seed);
    } /* Non-Lucky damage suffix is not a claimed complete damage oracle. */
    return 1;
}
/* The draw before the attack roll: one LCG step before seeds 0 and
 * UINT32_MAX, so the literal rolls and expected Luck stay the same. */
#define PRIOR_ZERO UINT32_C(0x779225E9)
#define PRIOR_MAX UINT32_C(0x0E13CC44)
int main(void)
{
    if(!genuine_c38(PRIOR_ZERO,-5,-10,50,-5)||!genuine_c38(PRIOR_ZERO,0,0,0,0)||!genuine_c38(PRIOR_ZERO,70,10,100,70)||
       !genuine_c38(PRIOR_MAX,-5,-10,50,-3)||!genuine_c38(PRIOR_MAX,70,10,100,68)||
       !api_bounds()||!api_positive_early_skip_and_legacy())return 1;
    puts("PASS admitted English F0230 live signed Luck and exact source bounds");return 0;
}
