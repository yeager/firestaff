/* Native F0213 -> F0324 fanout. The dead roster entries still roll before
 * F0321 rejects them; no roll is made for unused party slots. */
#define main projectile_birth_fixture_main
#include "test_dm1_native_projectile_birth_pc34_compat.c"
#undef main
#include "dm1_v1_throw_shoot_pc34_compat.h"

static int run_dead_roster_case(int hasSurvivor)
{
    static struct DungeonExplosion_Compat c15;
    static unsigned char rawC15[4];
    struct ExplosionCreateInput_Compat input = {0};
    struct RngState_Compat expected;
    struct CombatantChampionSnapshot_Compat defender;
    struct ChampionState_Compat survivor;
    DM1_ExplosionPartyDamageFanoutPlanPc34 fanout;
    DM1_ExplosionPartyChampionDamagePlanPc34 plan;
    DM1_ExplosionPartyChampionApplyPlanPc34 applied;
    int attack, roll = 0;

    CHECK(init_fixture(8, 1));
    memset(&c15, 0, sizeof(c15));
    memset(rawC15, 0xff, sizeof(rawC15));
    c15.next = THING_NONE;
    c15.type = 127;
    c15.centered = 1;
    c15.attack = 255;
    f.things.explosions = &c15;
    f.things.explosionCount = f.things.thingCounts[THING_TYPE_EXPLOSION] = 1;
    f.dungeon.header.thingCounts[THING_TYPE_EXPLOSION] = 1;
    f.things.rawThingData[THING_TYPE_EXPLOSION] = rawC15;
    for (int i = 0; i < 3; ++i) {
        struct ChampionState_Compat* c = &f.world.party.champions[i];
        c->hp.current = i == 2 && hasSurvivor ? 500 : 0;
        c->hp.maximum = c->stamina.current = c->stamina.maximum = 500;
        for (int j = 0; j < CHAMPION_ATTR_COUNT; ++j) c->attributes[j] = 50;
        for (int j = 0; j < CHAMPION_SLOT_COUNT; ++j) c->inventory[j] = THING_NONE;
    }
    input.explosionType = C000_EXPLOSION_FIREBALL;
    input.attack = 128;
    input.currentTick = 100;
    input.centered = 1;
    input.cell = EXPLOSION_CELL_CENTERED;
    input.ownerKind = PROJECTILE_OWNER_CHAMPION;
    input.ownerIndex = 0;
    input.creatorProjectileSlot = -1;

    expected = f.world.masterRng;
    /* F0213 computes the initial fireball AoE, then F0324 rolls once
     * for each of the three roster entries, including the two dead ones. */
    attack = (input.attack >> 1) + 1;
    attack += F0732_COMBAT_RngRandom_Compat(&expected, attack) + 1;
    CHECK(dm1_v1_explosion_party_damage_fanout_plan_pc34(
        attack, COMBAT_ATTACK_FIRE, 0x003f, &fanout));
    for (int i = 0; i < 3; ++i)
        roll = F0732_COMBAT_RngRandom_Compat(&expected, fanout.rngModulus);
    if (hasSurvivor) {
        CHECK(dm1_v1_explosion_party_champion_damage_plan_pc34(
            &fanout, 2, 1, 500, roll, &plan));
        CHECK(F0322_ORCH_BuildDefenderSnapshot_Compat(&f.world, 2,
            COMBAT_ATTACK_FIRE, &defender));
        survivor = f.world.party.champions[2];
        CHECK(dm1_v1_explosion_party_champion_apply_pc34(
            &plan, &defender, &expected, &survivor, &applied));
    }
    CHECK(F0887_ORCH_CreateSourceExplosion_Compat(&f.world, &input, 0));
    CHECK(f.world.masterRng.seed == expected.seed);
    CHECK(f.world.party.champions[0].hp.current == 0 &&
          f.world.party.champions[1].hp.current == 0 &&
          f.world.party.champions[2].hp.current ==
              (hasSurvivor ? survivor.hp.current : 0) &&
          (!hasSurvivor || survivor.hp.current < 500));
    F0883_WORLD_Free_Compat(&f.world);
    return 0;
}

int main(void)
{
    int mixed = run_dead_roster_case(1);
    int dead = run_dead_roster_case(0);
    return mixed || dead;
}
