/* I34E FIRES E170..E1F9 and 278D..27D1 independent boundary vectors.
 * Fixed seeds0,2,UINT32_MAX only: no seed search or candidate-derived oracle.
 * Bracket the hidden derived DEX with strict threshold equality/+1, stopping
 * at lucky escape so these tests do not assert full F0230 damage parity.
 * This additive API is absent from old archives: no baseline-link claim. */
#include "memory_combat_pc34_compat.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define CHECK(x) do { if(!(x)){fprintf(stderr,"FAIL I34E vector line%d: %s\n",__LINE__,#x);return 0;} } while(0)
static int damageCalls;
static int unused_damage(void *owner,int attack,int wounds,int attackType,
    struct RngState_Compat *rng,DM1ChampionDamageResult_Compat *out)
{
    (void)owner;(void)attack;(void)wounds;(void)attackType;(void)rng;
    damageCalls++;memset(out,0,sizeof(*out));return 1;
}
static void snapshots(struct CombatantCreatureSnapshot_Compat *a,
    struct CombatantChampionSnapshot_Compat *d)
{
    memset(a,0,sizeof(*a));memset(d,0,sizeof(*d));
    a->attackType=COMBAT_ATTACK_NORMAL;
    d->championIndex=0;d->currentHealth=100;d->dexterity=40;
    d->statisticLuck=120;d->statisticLuckMax=120;
    d->skillLevelParry=16; /* actual Archmaster; R16<=15 minus32 takes the low-attack branch */
    damageCalls=0;
}
/* Seed0 samples: base8=0, upper8=3, lower8=6, threshold32=16,
 * RANDOM4=3. If comparison is true, the fifth/sixth draws instead give
 * Luck's coin1 and percent76: early lucky return, statistic unchanged.
 * End states after5/6: cb9e7f3f / 05eef81e. */
static int bracket(int dex,int load,int maximum,int rest,int expected)
{
    for(int above=0;above<2;above++){
        struct CombatantCreatureSnapshot_Compat a;
        struct CombatantChampionSnapshot_Compat d;
        struct CombatResult_Compat out;
        DM1CreatureMeleePostlude_Compat post;
        DM1F0230DexteritySourceInputPc34_Compat source={dex,load,maximum,rest};
        struct RngState_Compat rng={0};
        snapshots(&a,&d);a.dexterity=expected+above;
        CHECK(F0736_COMBAT_ResolveCreatureMeleeForI34ESource_Compat(
            &a,&d,&rng,&out,unused_damage,NULL,&post,&source));
        CHECK(out.rawAttackRoll==16&&out.rngCallCount==(above?6:5));
        CHECK(rng.seed==(above?UINT32_C(0x05eef81e):UINT32_C(0xcb9e7f3f)));
        CHECK(!damageCalls&&!out.hitLanded&&!out.damageApplied&&d.statisticLuck==120);
    }
    return 1;
}
static int arithmetic_boundaries(void)
{
    CHECK(bracket(40,0,100,0,20));   /* 40/2 */
    CHECK(bracket(40,50,100,0,15));  /* (40 -20*50/100)/2 */
    CHECK(bracket(40,100,100,0,10)); /* (40 -20)/2 */
    CHECK(bracket(40,200,100,0,7));  /* 0 -> clamp2 ->1 -> lower7 */
    CHECK(bracket(0,0,100,0,7));     /* zeroDEX -> clamp2 -> lower7 */
    CHECK(bracket(250,0,100,0,97));  /*125 -> upper97 */
    /* Abstract F0311 arithmetic only: source-rest1 with snapshot-rest0
     * is not a valid live F0230 state, which wakes before PARRY. */
    CHECK(bracket(40,0,100,1,10));
    return 1;
}
static int word_and_luck(void)
{
    struct CombatantCreatureSnapshot_Compat a;
    struct CombatantChampionSnapshot_Compat d;
    struct CombatResult_Compat out;
    DM1CreatureMeleePostlude_Compat post;
    DM1F0230DexteritySourceInputPc34_Compat source={40,0,100,0};
    struct RngState_Compat rng={2};
    snapshots(&a,&d);
    /* Seed2 F0311=22, threshold32=4: 4+0-16=-12 -> WORD65524.
     * Comparison true skips RANDOM4; Luck coin1,percent33,random240175
     * takes its non-early lucky branch and decreases120 to118. */
    CHECK(F0736_COMBAT_ResolveCreatureMeleeForI34ESource_Compat(
        &a,&d,&rng,&out,unused_damage,NULL,&post,&source));
    CHECK(out.rawAttackRoll==4&&out.rngCallCount==7&&rng.seed==UINT32_C(0x5b253fdb));
    CHECK(d.statisticLuck==118&&!damageCalls&&!out.hitLanded);
    snapshots(&a,&d);rng.seed=UINT32_MAX;a.dexterity=30;
    /* MAX seed: F0311=20, threshold6+30-16=20 equality; RANDOM4=0.
     * Luck coin1,percent22,random240140 -> lucky; eight draws total. */
    CHECK(F0736_COMBAT_ResolveCreatureMeleeForI34ESource_Compat(
        &a,&d,&rng,&out,unused_damage,NULL,&post,&source));
    CHECK(out.rawAttackRoll==6&&out.rngCallCount==8&&rng.seed==UINT32_C(0x1980fc27));
    CHECK(d.statisticLuck==118&&!damageCalls&&!out.hitLanded);
    snapshots(&a,&d);rng.seed=2;d.statisticLuck=0;
    /* Same unsigned comparison. Luck coin1/percent33 fails with Luck0,
     * consuming no random(luck). Source F0230 next draws wound16, attack16,
     * then the low-attack random2=1 exits MISS before F0321 callback.
     * This bounded continuation proves Luck failure reaches damage work,
     * not full damage parity: exact nine-draw state688c334d. */
    CHECK(F0736_COMBAT_ResolveCreatureMeleeForI34ESource_Compat(
        &a,&d,&rng,&out,unused_damage,NULL,&post,&source));
    CHECK(out.rawAttackRoll==4&&out.rngCallCount==9&&rng.seed==UINT32_C(0x688c334d));
    CHECK(d.statisticLuck==2&&!damageCalls&&!out.hitLanded&&!out.damageApplied);
    return 1;
}
static int skip_and_invalid(void)
{
    struct CombatantCreatureSnapshot_Compat a;
    struct CombatantChampionSnapshot_Compat d;
    struct CombatResult_Compat out;
    DM1CreatureMeleePostlude_Compat post;
    DM1F0230DexteritySourceInputPc34_Compat invalid={40,0,0,0};
    struct RngState_Compat rng={0};
    snapshots(&a,&d);
    CHECK(!F0736_COMBAT_ResolveCreatureMeleeForI34ESource_Compat(
        &a,&d,&rng,&out,unused_damage,NULL,&post,&invalid));
    CHECK(rng.seed==0&&!out.rngCallCount&&!damageCalls);
    for(int rest=0;rest<2;rest++){
        snapshots(&a,&d);rng.seed=UINT32_MAX;
        if(rest)d.isResting=1;else a.dexterity=255;
        /* F0311/threshold validation and draws skipped. The three source
         * wound/attack/low-attack-miss draws remain, ending24404908. */
        CHECK(F0736_COMBAT_ResolveCreatureMeleeForI34ESource_Compat(
            &a,&d,&rng,&out,unused_damage,NULL,&post,&invalid));
        CHECK(out.rngCallCount==3&&rng.seed==UINT32_C(0x24404908));
        CHECK(!damageCalls&&!out.hitLanded&&d.statisticLuck==120);
    }
    snapshots(&a,&d);rng.seed=2;d.currentHealth=0;
    CHECK(F0736_COMBAT_ResolveCreatureMeleeForI34ESource_Compat(
        &a,&d,&rng,&out,unused_damage,NULL,&post,&invalid));
    CHECK(rng.seed==2&&!out.rngCallCount&&!damageCalls);
    return 1;
}
static int legacy_contract(void)
{
    struct CombatantCreatureSnapshot_Compat a;
    struct CombatantChampionSnapshot_Compat d;
    struct CombatResult_Compat out;
    DM1CreatureMeleePostlude_Compat post;
    struct RngState_Compat rng={2};
    snapshots(&a,&d);
    /* Existing API: rawDEX40 vs signed threshold12-16=-4 is false;
     * second RANDOM4=3 skips Luck and returns MISS: no F0311 samples. */
    CHECK(F0736_COMBAT_ResolveCreatureMeleeForSource_Compat(
        &a,&d,&rng,&out,unused_damage,NULL,&post));
    CHECK(out.rawAttackRoll==12&&out.rngCallCount==2&&rng.seed==UINT32_C(0x52b3abcc));
    CHECK(d.statisticLuck==120&&!damageCalls&&!out.hitLanded&&!out.damageApplied);
    return 1;
}
int main(void)
{
    if(!arithmetic_boundaries()||!word_and_luck()||!skip_and_invalid()||!legacy_contract())return 1;
    puts("PASS independent I34E F0311 boundaries/order/WORD/short-circuits and legacy gate");
    return 0;
}
