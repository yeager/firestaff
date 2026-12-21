#include <stdio.h>
#include <string.h>

#include "memory_movement_pc34_compat.h"
#include "memory_tick_orchestrator_pc34_compat.h"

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
    return ok ? 0 : 1;
}
