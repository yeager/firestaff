/* Synthetic arithmetic contract, independent expected constants generated
 * from oracle.py's instruction-annotated PC34 model. Never gameplay evidence. */
#include "dm1_v1_melee_action_f0402_pc34_compat.h"
#include "memory_champion_state_pc34_compat.h"
#include <stdio.h>
#include <string.h>
static const struct Case { const char* name; unsigned v[23]; int damage,hit,calls;unsigned rng;int luck; } cases[]={
 {"loaded",{100,100,0,0,50,1000,1000,0,0,0,4,36,19,30,20,4,1,0,0,324508639u,20,1,100},1,1,16,0x3bfb992fu,20},
 {"rest",{50,100,1,0,50,1000,1000,0,0,0,4,36,19,30,25,4,1,0,0,324508639u,20,1,100},3,1,19,0xd149d3f8u,20},
 {"dark",{50,100,0,5,50,1000,1000,0,0,0,4,36,19,30,30,4,1,0,0,324508639u,20,1,100},3,1,19,0xd149d3f8u,20},
 {"light-pair",{50,100,0,0,50,1000,1000,0,0,0,4,36,19,30,30,4,1,0,0,324508639u,20,1,100},1,1,16,0x3bfb992fu,20},
 {"low-pc",{100,100,0,0,50,450,1000,0,0,0,4,36,19,30,20,4,1,0,0,324508639u,20,1,100},5,1,13,0xd3a2702au,20},
 {"low-mega",{100,100,0,0,50,450,1000,0,0,1,4,36,19,30,20,4,1,0,0,324508639u,20,1,100},1,1,16,0x3bfb992fu,20},
 {"legs-boots",{100,100,0,0,50,1000,1000,16,1,0,4,36,19,30,20,4,1,0,0,324508639u,20,1,100},1,1,16,0x3bfb992fu,20},
 {"hand-wound",{100,100,0,0,50,1000,1000,2,0,0,4,36,19,30,20,4,1,0,0,324508639u,20,1,100},1,1,16,0x3bfb992fu,20},
 {"high-defense",{100,100,0,0,50,1000,1000,0,0,0,4,36,19,200,20,4,1,0,0,324508639u,20,1,100},1,1,16,0x3bfb992fu,20},
 {"miss",{1,100,0,0,50,1000,1000,0,0,0,4,36,19,30,100,4,1,0,0,1u,20,1,100},0,0,7,0x8548e896u,22},
 {"nonmaterial",{100,100,0,0,50,1000,1000,0,0,0,4,36,19,30,20,4,0,0,0,324508639u,20,1,100},0,0,0,0x13579bdfu,20},
 {"nonmaterial-admit",{100,100,0,0,50,1000,1000,0,0,0,4,36,19,30,20,4,0,1,0,324508639u,20,1,100},1,1,16,0x3bfb992fu,20},
 {"dex255",{100,100,0,0,50,1000,1000,0,0,0,4,36,19,30,255,4,1,0,0,324508639u,20,1,100},0,0,0,0x13579bdfu,20},
 {"candidate",{100,100,0,0,50,1000,1000,0,0,0,4,36,19,30,20,4,1,0,1,324508639u,20,1,100},0,0,0,0x13579bdfu,20},
 {"negative-threshold",{100,100,0,0,50,1000,1000,0,0,0,4,36,19,30,5,0,1,0,0,324508639u,20,1,100},5,1,19,0xd149d3f8u,20},
 {"threshold-zero",{100,100,0,0,50,1000,1000,0,0,0,4,36,19,30,16,0,1,0,0,324508639u,20,1,100},1,1,16,0x3bfb992fu,20},
 {"critical",{100,100,0,0,50,1000,1000,0,0,0,64,36,19,30,20,4,1,0,0,324508639u,20,1,100},28,1,13,0xd3a2702au,20},
 {"signed-luck-negative",{1,100,0,0,50,1000,1000,0,0,0,4,36,19,30,100,4,1,0,0,1u,252,240,100},0,0,6,0xb8403497u,254},
 {"signed-luck-zero",{1,100,0,0,50,1000,1000,0,0,0,4,36,19,30,100,4,1,0,0,1u,0,1,100},0,0,6,0xb8403497u,2},
 {"signed-luck-upper-byte",{1,100,0,0,50,1000,1000,0,0,0,4,36,19,30,100,4,1,0,0,1u,5,128,200},0,0,7,0x8548e896u,200},
 {"weak-phase-00",{255,100,0,0,50,1000,1000,0,0,0,4,36,19,200,20,4,1,0,0,1u,20,1,100},4,1,16,0xa9fca1d1u,20},
 {"weak-phase-01",{255,100,0,0,50,1000,1000,0,0,0,4,36,19,200,20,4,1,0,0,3141592632u,20,1,100},0,0,9,0x2e23748bu,20},
 {"weak-phase-02",{255,100,0,0,50,1000,1000,0,0,0,4,36,19,200,20,4,1,0,0,2940127203u,20,1,100},5,1,18,0xb650f965u,20},
 {"weak-phase-03",{255,100,0,0,50,1000,1000,0,0,0,4,36,19,200,20,4,1,0,0,4284421362u,20,1,100},5,1,18,0xec8c94ccu,20},
 {"weak-phase-04",{255,100,0,0,50,1000,1000,0,0,0,4,36,19,200,20,4,1,0,0,1393040021u,20,1,100},4,1,16,0xb650f965u,20},
 {"weak-phase-05",{255,100,0,0,50,1000,1000,0,0,0,4,36,19,200,20,4,1,0,0,1552845372u,20,1,100},6,1,18,0x501e35a6u,20},
 {"weak-phase-06",{255,100,0,0,50,1000,1000,0,0,0,4,36,19,200,20,4,1,0,0,3091215511u,20,1,100},3,1,18,0xe5029239u,20},
 {"weak-phase-07",{255,100,0,0,50,1000,1000,0,0,0,4,36,19,200,20,4,1,0,0,2236147862u,20,1,100},4,1,16,0x501e35a6u,20},
 {"weak-phase-08",{255,100,0,0,50,1000,1000,0,0,0,4,36,19,200,20,4,1,0,0,2789713513u,20,1,100},2,1,19,0xb3cd1c8au,20},
 {"weak-phase-09",{255,100,0,0,50,1000,1000,0,0,0,4,36,19,200,20,4,1,0,0,3881473664u,20,1,100},1,1,18,0xb3cd1c8au,20},
 {"weak-phase-10",{255,100,0,0,50,1000,1000,0,0,0,4,36,19,200,20,4,1,0,0,774075531u,20,1,100},3,1,16,0x4f9d84dbu,20},
 {"weak-phase-11",{255,100,0,0,50,1000,1000,0,0,0,4,36,19,200,20,4,1,0,0,2729467514u,20,1,100},1,1,18,0x5e4f3b94u,20},
 {"weak-phase-12",{255,100,0,0,50,1000,1000,0,0,0,4,36,19,200,20,4,1,0,0,3395434365u,20,1,100},0,0,9,0xec8c94ccu,20},
 {"weak-phase-13",{255,100,0,0,50,1000,1000,0,0,0,4,36,19,200,20,4,1,0,0,4284354308u,20,1,100},1,1,16,0x5e4f3b94u,20},
 {"weak-phase-14",{255,100,0,0,50,1000,1000,0,0,0,4,36,19,200,20,4,1,0,0,302398399u,20,1,100},4,1,16,0xc474710fu,20},
 {"weak-phase-15",{255,100,0,0,50,1000,1000,0,0,0,4,36,19,200,20,4,1,0,0,965089950u,20,1,100},2,1,16,0x5ecb59aeu,20}
};
/* PROJEXPL.C F0231 before MEDIA720 on seeds 1 to 4000: what other builds of
 * the program do differently. Returns the number of hits. */
static int edition_hits(int edition, int creatureDexterity, int palette, int luck,
                        unsigned *outRng)
{
    int hits = 0;
    *outRng = 0;
    for (unsigned seed = 1; seed <= 4000; ++seed) {
        struct CombatantChampionSnapshot_Compat a = {0};
        struct CombatantCreatureSnapshot_Compat d = {0};
        struct WeaponProfile_Compat weapon = {0};
        struct RngState_Compat rng = {seed * 2654435761u};
        DM1_MeleeNativeSourceInputPc34 src = {0};
        DM1_MeleeF0231ResolveRuntimeInputPc34 in = {0};
        DM1_MeleeF0231ResolveRuntimePlanPc34 out;
        a.currentHealth = 100;
        a.statisticLuck = luck;
        a.statisticLuckMin = 1;
        a.statisticLuckMax = 250;
        d.creatureType = 12;
        d.healthBefore = 100;
        d.dexterity = creatureDexterity;
        weapon.damageFactor = 32;
        weapon.hitProbability = 40;
        src.edition = edition;
        src.currentDexterity = 60;
        src.maximumLoad = 1000;
        src.paletteIndex = palette;
        src.strength.championStrength = 50;
        src.strength.currentStamina = src.strength.maximumStamina = 1000;
        in.groupCount = 1;
        if (!dm1_v1_melee_resolve_runtime_f0231_for_source_pc34(
                &a, &weapon, &d, &rng, &in, &src, &out)) return -1;
        hits += out.combatResult.hitLanded != 0;
        *outRng = *outRng * 31u + rng.seed;
    }
    return hits;
}

static int count_damage(void *context, int rawAttack, int allowedWounds,
    int attackType, struct RngState_Compat *rng,
    DM1ChampionDamageResult_Compat *result)
{
    ++*(int*)context;
    (void)rawAttack; (void)allowedWounds;
    (void)attackType; (void)rng;
    memset(result, 0, sizeof(*result));
    return 1;
}

/* F0230: how often a creature hits a champion with this load. */
static int creature_hits(DM1MeleeEdition edition, int creatureDexterity, int load)
{
    int hits = 0;
    for (unsigned seed = 1; seed <= 4000; ++seed) {
        struct CombatantCreatureSnapshot_Compat c = {0};
        struct CombatantChampionSnapshot_Compat a = {0};
        struct RngState_Compat rng = {seed * 2654435761u};
        struct CombatResult_Compat out;
        DM1CreatureMeleePostlude_Compat postlude;
        DM1F0230DexteritySourceInputPc34_Compat dex = {0};
        a.currentHealth = 100;
        a.dexterity = 60;
        a.useLegacyF0308LuckRange = 1;
        c.creatureType = 12;
        c.dexterity = creatureDexterity;
        c.attack = 50;
        dex.currentDexterity = 60;
        dex.load = load;
        dex.maximumLoad = 1000;
        if (!F0736_COMBAT_ResolveCreatureMeleeForAtariF20Source_Compat(
                &c, &a, &rng, &out, count_damage, &hits, &postlude, &dex, edition))
            return -1;
    }
    return hits;
}

static int check_editions(void)
{
    unsigned rng[2];
    int bad = 0;
#define EXPECT(ok, text) do { if (!(ok)) { fprintf(stderr, "FAIL %s\n", text); bad = 1; } } while (0)
    EXPECT(edition_hits(DM1_MELEE_EDITION_UNKNOWN, 40, 5, 20, rng) <
           edition_hits(DM1_MELEE_EDITION_UNKNOWN, 40, 0, 20, rng + 1),
           "darkness makes PC 3.4 miss");
    (void)edition_hits(DM1_MELEE_EDITION_ATARI_AMIGA2, 40, 5, 20, rng);
    (void)edition_hits(DM1_MELEE_EDITION_ATARI_AMIGA2, 40, 0, 20, rng + 1);
    EXPECT(rng[0] == rng[1], "darkness changes nothing on Atari ST and Amiga 2.x");
    EXPECT(edition_hits(DM1_MELEE_EDITION_UNKNOWN, 255, 0, 20, rng) == 0 &&
           edition_hits(DM1_MELEE_EDITION_ATARI_AMIGA2, 255, 0, 20, rng) > 500,
           "only MEDIA720 makes dexterity 255 untouchable");
    /* A negative threshold is the largest unsigned word with 16-bit int. */
    EXPECT(edition_hits(DM1_MELEE_EDITION_FMTOWNS, 0, 0, 20, rng) >
           edition_hits(DM1_MELEE_EDITION_ATARI_AMIGA2, 0, 0, 20, rng + 1) + 500,
           "slow creatures need luck on Atari ST and Amiga, not on FM Towns");
    /* MEDIA029 draws below Luck, later builds below twice Luck. */
    EXPECT(edition_hits(DM1_MELEE_EDITION_AMIGA36, 90, 0, 50, rng) >
           edition_hits(DM1_MELEE_EDITION_ATARI_AMIGA2, 90, 0, 50, rng + 1) + 200,
           "Luck counts double from MEDIA722");
    EXPECT(creature_hits(DM1_MELEE_EDITION_ATARI_AMIGA2, 40, 1000) >
           creature_hits(DM1_MELEE_EDITION_ATARI_AMIGA2, 40, 0) + 200,
           "a loaded champion is easier to hit");
    EXPECT(creature_hits(DM1_MELEE_EDITION_ATARI_AMIGA2, 0, 0) >
           creature_hits(DM1_MELEE_EDITION_FMTOWNS, 0, 0) + 500,
           "slow creatures hit more often on Atari ST and Amiga");
#undef EXPECT
    return bad;
}

int main(void) {
 int failures=check_editions();
 for(unsigned k=0;k<sizeof(cases)/sizeof(cases[0]);++k) {
  const struct Case* c=cases+k;const unsigned* v=c->v;
  struct CombatantChampionSnapshot_Compat a={0};
  struct CombatantCreatureSnapshot_Compat d={0};
  struct WeaponProfile_Compat weapon={0};
  struct ChampionState_Compat champion={0};
  struct RngState_Compat rng={v[19]};
  DM1_MeleeNativeSourceInputPc34 src={0};
  DM1_MeleeF0231ResolveRuntimeInputPc34 in={0};
  DM1_MeleeF0231ResolveRuntimePlanPc34 out;
  a.currentHealth=100;a.dexterity=v[0];a.skillLevelAction=v[10];
  a.statisticLuck=v[20];a.statisticLuckMin=v[21];a.statisticLuckMax=v[22];
  a.actionHandIcon=36;
  d.creatureType=12;d.healthBefore=100;d.dexterity=v[14];d.defense=v[13];
  d.doubledMapDifficulty=v[15];d.attributes=v[16]?0:0x40;d.isCandidateInvulnerable=v[18];
  weapon.damageFactor=16;weapon.hitProbability=26|(v[17]?0x8000:0);
  champion.attributes[CHAMPION_ATTR_STRENGTH]=v[4];champion.stamina.current=v[5];
  champion.stamina.maximum=v[6];champion.wounds=v[7];
  src.currentDexterity=v[0];src.load=v[1];src.resting=v[2];src.paletteIndex=v[3];
  src.firstOperandFirst=v[9];
  src.maximumLoad=F0309_CHAMPION_GetMaximumLoadForSource_Compat(&champion,v[8]?119:0,v[9]);
  src.strength.championStrength=v[4];src.strength.currentStamina=v[5];src.strength.maximumStamina=v[6];
  src.strength.actionHandWounded=(v[7]&2)!=0;src.strength.hasActionHandWeapon=1;
  src.strength.weaponSkillBonus=v[10];src.strength.objectWeight=v[11];src.strength.weaponStrength=v[12];
  in.groupCount=1;
#ifdef F0231_BASELINE
  /* Current M10 eagerly samples F0312 and passes raw DEX to legacy kernel.
   * This is a source-only counterfactual, never a gameplay state override. */
  DM1_MeleeF0312StrengthPlanPc34 oldStrength;
  src.strength.maximumLoad=src.maximumLoad;
  if(!v[18]) {
   src.strength.random16=F0732_COMBAT_RngRandom_Compat(&rng,16);
   dm1_v1_melee_strength_plan_f0312_pc34(&src.strength,&oldStrength);
   a.strengthActionHand=oldStrength.strengthActionHand;
  }
  int valid=dm1_v1_melee_resolve_runtime_f0231_pc34(&a,&weapon,&d,&rng,&in,&out);
  if(!v[18])++out.combatResult.rngCallCount;
#else
  int valid=dm1_v1_melee_resolve_runtime_f0231_for_source_pc34(&a,&weapon,&d,&rng,&in,&src,&out);
#endif
  if(!valid || out.combatResult.damageApplied!=c->damage || out.combatResult.hitLanded!=c->hit ||
     out.combatResult.rngCallCount!=c->calls || rng.seed!=c->rng || a.statisticLuck!=c->luck) {
   fprintf(stderr,"FAIL %s valid%d damage%d/%d hit%d/%d calls%d/%d RNG%08x/%08x\n",c->name,valid,
    out.combatResult.damageApplied,c->damage,out.combatResult.hitLanded,c->hit,
    out.combatResult.rngCallCount,c->calls,rng.seed,c->rng);++failures;
  } else printf("PASS %s damage%d calls%d RNG%08x\n",c->name,c->damage,c->calls,c->rng);
 }
 return !!failures;
}
