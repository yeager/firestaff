#include <stdio.h>
#include <string.h>

#include "memory_movement_pc34_compat.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_skill_experience_pc34_compat.h"

typedef struct PitProbe {
    int calls;
    int ropePending;
    int ropeHops;
    int injuryHops;
    int maps[2];
} PitProbe;

static int pit_hop(void* opaque, const struct PartyState_Compat* party,
    int mapIndex, int mapX, int mapY, int ordinal,
    struct PostMoveResolution_Compat* resolution)
{
    PitProbe* probe = (PitProbe*)opaque;
    (void)party;
    (void)resolution;
    if (probe->calls >= 2 || ordinal != probe->calls ||
        mapX != 1 || mapY != 1) return 0;
    probe->maps[probe->calls++] = mapIndex;
    if (probe->ropePending) {
        probe->ropePending = 0;
        ++probe->ropeHops;
    } else {
        ++probe->injuryHops;
    }
    return 1;
}

static int check(int condition, const char* message)
{
    if (!condition) fprintf(stderr, "FAIL %s\n", message);
    return condition;
}

int main(void)
{
    struct DungeonDatState_Compat dungeon = {0};
    struct DungeonMapDesc_Compat maps[3] = {0};
    struct DungeonMapTiles_Compat tiles[3] = {0};
    struct PartyState_Compat party = {0};
    struct PostMoveResolution_Compat result;
    unsigned char squares[3][9] = {{0}};
    PitProbe probe = {0};
    int ok = 1;

    for (int i = 0; i < 3; ++i) {
        maps[i].width = 3;
        maps[i].height = 3;
        maps[i].level = i;
        tiles[i].squareData = squares[i];
        tiles[i].squareCount = 9;
    }
    squares[0][4] = (DUNGEON_ELEMENT_PIT << 5) | 0x08;
    squares[1][4] = (DUNGEON_ELEMENT_PIT << 5) | 0x08;
    dungeon.header.mapCount = 3;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    dungeon.loaded = 1;
    dungeon.tilesLoaded = 1;
    party.mapX = 1;
    party.mapY = 1;
    party.championCount = 1;
    party.champions[0].present = 1;
    party.champions[0].hp.current = 100;

    probe.ropePending = 1;
    ok &= check(F0704_MOVEMENT_ResolvePostMoveEnvironmentWithPitEffect_Compat(
        &dungeon, NULL, &party, 0, pit_hop, &probe, &result), "resolve rope chain");
    ok &= check(result.pitCount == 2 && result.finalMapIndex == 2,
        "two pit hops reach level two");
    ok &= check(probe.calls == 2 && probe.maps[0] == 1 && probe.maps[1] == 2,
        "callback observes every destination in order");
    ok &= check(probe.ropeHops == 1 && probe.injuryHops == 1,
        "rope applies only to first hop");
    ok &= check(result.championFallDamage[0] == 0,
        "native callback suppresses legacy fixed fall damage");

    memset(&probe, 0, sizeof(probe));
    ok &= check(F0704_MOVEMENT_ResolvePostMoveEnvironmentWithPitEffect_Compat(
        &dungeon, NULL, &party, 0, pit_hop, &probe, &result), "resolve unroped chain");
    ok &= check(probe.ropeHops == 0 && probe.injuryHops == 2,
        "unroped descent applies injury on both hops");

    ok &= check(F0704_MOVEMENT_ResolvePostMoveEnvironment_Compat(
        &dungeon, NULL, &party, 0, &result), "resolve legacy chain");
    ok &= check(result.championFallDamage[0] == 40,
        "legacy caller retains fixed fall receipt");

    {
        /* F0267's for (count=100; --count;) processes 99 squares.
         * Two audible, rotating teleporters make the odd boundary observable. */
        struct DungeonDatState_Compat chain = {0};
        struct DungeonMapDesc_Compat map = {0};
        struct DungeonMapTiles_Compat tile = {0};
        struct DungeonThings_Compat things = {0};
        struct DungeonTeleporter_Compat teleporters[2] = {{0}};
        struct PartyState_Compat traveler = {0};
        unsigned char squares[2] = {
            (DUNGEON_ELEMENT_TELEPORTER << 5) | 0x18,
            (DUNGEON_ELEMENT_TELEPORTER << 5) | 0x18
        };
        unsigned short heads[2] = {THING_TYPE_TELEPORTER << 10,
                                  (THING_TYPE_TELEPORTER << 10) | 1};
        map.width = 2;
        map.height = 1;
        tile.squareData = squares;
        tile.squareCount = 2;
        chain.header.mapCount = 1;
        chain.maps = &map;
        chain.tiles = &tile;
        chain.tilesLoaded = 1;
        things.squareFirstThings = heads;
        things.squareFirstThingCount = 2;
        things.teleporters = teleporters;
        things.teleporterCount = 2;
        teleporters[0].targetMapX = 1;
        teleporters[0].rotation = 1;
        teleporters[1].rotation = 2;
        for (int i = 0; i < 2; ++i) {
            teleporters[i].scope = 2;
            teleporters[i].audible = 1;
        }
        ok &= check(F0704_MOVEMENT_ResolvePostMoveEnvironment_Compat(
            &chain, &things, &traveler, 0, &result), "resolve cyclic teleporters");
        ok &= check(result.teleporterCount == 99 && result.chainCount == 99 &&
                    result.teleporterAudibleCount == 99,
                    "native chain admits 99 hops and sound requests");
        ok &= check(result.finalMapIndex == 0 && result.finalMapX == 1 &&
                    result.finalMapY == 0 && result.finalDirection == 0,
                    "odd chain preserves native final position and rotation");
        ok &= check(result.teleporterAudibleHops[0].mapX == 1 &&
                    result.teleporterAudibleHops[98].mapX == 1,
                    "sound receipts retain first and final destinations");
    }

    {
        static struct GameWorld_Compat world;
        DM1PitHopSourceContext_Compat source = {0};
        struct TickResult_Compat tick = {0};
        world.party.championCount = 1;
        world.party.champions[0].present = 1;
        world.party.champions[0].hp.current = 100;
        world.party.champions[0].stamina.current = 100;
        world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] = 50;
        world.party.champions[0].load = 100;
        source.world = &world;
        source.result = &tick;
        source.ropePending = 1;
        ok &= check(F0899_ORCH_ApplySourcePitHop_Compat(&source, &world.party,
            1, 1, 1, 0, &result), "native first rope hop");
        ok &= check(source.ropePending == 0, "native rope cleared after first hop");
        ok &= check(world.party.champions[0].stamina.current < 100,
            "native rope charges stamina");
        ok &= check(world.pendingChampionCombat[0].damageApplied == 0,
            "rope with sufficient stamina avoids pending damage");
        ok &= check(F0899_ORCH_ApplySourcePitHop_Compat(&source, &world.party,
            2, 1, 1, 1, &result), "native second unroped hop");
        ok &= check(world.pendingChampionCombat[0].damageApplied > 0,
            "native unroped hop stages injury");
        ok &= check((world.pendingChampionCombat[0].woundMaskAdded & ~0x0030) == 0,
            "native fall wounds are confined to legs and feet");
        ok &= check(world.party.champions[0].hp.current == 100,
            "native fall injury awaits source damage boundary");
        world.pendingChampionCombat[0].damageApplied = 0;
        world.party.champions[0].stamina.current = 1;
        source.ropePending = 1;
        ok &= check(F0899_ORCH_ApplySourcePitHop_Compat(&source, &world.party,
            1, 1, 1, 0, &result), "native rope stamina underflow");
        ok &= check(world.party.champions[0].stamina.current == 0 &&
            world.pendingChampionCombat[0].damageApplied > 0,
            "rope stamina underflow stages normal damage");
    }
    {
        static struct GameWorld_Compat early, late;
        DM1PitHopSourceContext_Compat source = {0};
        struct PostMoveResolution_Compat resolution = {0};
        struct RngState_Compat probe;
        int ninja, attack;
        early.party.championCount = 1;
        early.party.champions[0].present = 1;
        early.party.champions[0].hp.current = 100;
        early.lifecycle.champions[0].skills20[DM1_SKILL_IDX_NINJA].experience = 16000;
        early.pc34PreserveMegamaxF0307Bug = 1;
        late = early;
        late.pc34PreserveMegamaxF0307Bug = 0;
        ninja = F0888_ORCH_GetChampionF0303SkillLevel_Compat(&late, 0, DM1_SKILL_IDX_NINJA);
        probe = early.masterRng;
        attack = 17 + F0732_COMBAT_RngRandom_Compat(&probe, 6);
        source.world = &early;
        ok &= check(F0899_ORCH_ApplySourcePitHop_Compat(&source, &early.party,
            1, 1, 1, 0, &resolution), "Atari pit damage resolves");
        source.world = &late;
        ok &= check(F0899_ORCH_ApplySourcePitHop_Compat(&source, &late.party,
            1, 1, 1, 0, &resolution), "PC34 pit damage resolves");
        ok &= check(ninja > 0 && early.pendingChampionCombat[0].damageApplied ==
            ((attack * 130) >> 6) &&
            late.pendingChampionCombat[0].damageApplied == ((attack * (130 - ninja)) >> 6),
            "F0321 MEDIA720 applies Ninja only on later editions");
    }
    {
        static struct GameWorld_Compat world;
        struct CombatAction_Compat action = {0};
        struct RngState_Compat probe;
        int expected;
        ok &= check(F0730_TIMELINE_InitNativePC34_Compat(&world.timeline, 0, 32),
            "native F0324 timeline");
        world.party.championCount = 2;
        world.party.champions[0].present = 1; /* dead roster slot still rolls */
        world.party.champions[1].present = 1;
        world.party.champions[1].hp.current = 100;
        action.rawAttackValue = 20;
        action.attackTypeCode = COMBAT_ATTACK_NORMAL;
        probe = world.masterRng;
        (void)F0732_COMBAT_RngRandom_Compat(&probe, 6);
        expected = 17 + F0732_COMBAT_RngRandom_Compat(&probe, 6);
        ok &= check(F0324_ORCH_DamageParty_Compat(&world, &action, NULL),
            "native F0324 handles party");
        ok &= check(world.party.champions[1].hp.current == 100 &&
            world.pendingChampionCombat[1].damageApplied == expected,
            "F0324 stages damage without applying HP before F0320");
        ok &= check(world.masterRng.seed == probe.seed,
            "F0324 rolls for dead and living roster entries");
        memset(&world.pendingChampionCombat[1], 0, sizeof(world.pendingChampionCombat[1]));
        world.pc34PreserveMegamaxF0307Bug = 1;
        action.attackTypeCode = COMBAT_ATTACK_SELF;
        probe = world.masterRng;
        (void)F0732_COMBAT_RngRandom_Compat(&probe, 6);
        expected = 17 + F0732_COMBAT_RngRandom_Compat(&probe, 6);
        ok &= check(F0324_ORCH_DamageParty_Compat(&world, &action, NULL),
            "native F0324 self damage");
        ok &= check(world.party.champions[1].hp.current == 100 &&
            world.pendingChampionCombat[1].damageApplied == ((expected * 130) >> 6),
            "F0324 uses live F0321 scaling and stages self damage");
        {
            DM1RuntimeContext_Compat context = {0};
            memset(&world.pendingChampionCombat[1], 0, sizeof(world.pendingChampionCombat[1]));
            context.candidateChampionOrdinal = 2;
            action.attackTypeCode = COMBAT_ATTACK_NORMAL;
            probe = world.masterRng;
            (void)F0732_COMBAT_RngRandom_Compat(&probe, 6);
            (void)F0732_COMBAT_RngRandom_Compat(&probe, 6);
            ok &= check(!F0324_ORCH_DamagePartyWithContext_Compat(&world, &action, NULL, &context) &&
                !world.pendingChampionCombat[1].damageApplied &&
                world.masterRng.seed == probe.seed,
                "F0324 rolls for the mirror candidate before F0321 rejects damage");
        }
    }
    {
        static struct GameWorld_Compat world;
        DM1IigsWallBumpResult_Compat bump;
        DM1RuntimeContext_Compat context = {0};
        ok &= check(F0730_TIMELINE_InitNativePC34_Compat(&world.timeline, 0, 32),
            "native wall bump timeline");
        world.party.mapX = world.party.mapY = 2;
        world.party.championCount = 1;
        world.party.champions[0].present = 1;
        world.party.champions[0].hp.current = 100;
        ok &= check(F0321G_WORLD_StageWallBumpWithContext_Compat(
            &world, 3, 2, 1, 2, &context, &bump), "PC wall bump resolves");
        ok &= check(bump.damagePositive && world.pendingChampionCombat[0].damageApplied ==
            bump.totalDamage && world.party.champions[0].hp.current == 100,
            "PC wall bump stages damage once before F0320");
    }
    return ok ? 0 : 1;
}
