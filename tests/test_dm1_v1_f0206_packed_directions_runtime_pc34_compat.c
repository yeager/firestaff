#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include "dm1_v1_c14_layout_pc34_compat.h"
#include "dm1_v1_c15_layout_pc34_compat.h"
#include "dm1_v1_group_active_state_pc34_compat.h"

static int expect(int condition, const char* label)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", label);
        return 0;
    }
    return 1;
}

/* M10's F0202 admission walks the authenticated C04 bytes, not just the
 * decoded test mirror. Keep local fixtures source-shaped. */
static void authenticate_group_c04(struct DungeonThings_Compat* things,
                                   const struct DungeonGroup_Compat* group,
                                   unsigned char rawGroup[16])
{
    unsigned short packed;

    memset(rawGroup, 0, 16);
    packed = (unsigned short)((group->behavior & 0x0fu) |
                              ((group->count & 0x03u) << 5) |
                              ((group->direction & 0x03u) << 8) |
                              ((group->doNotDiscard & 0x01u) << 10));
    rawGroup[0] = (unsigned char)(group->next & 0xffu);
    rawGroup[1] = (unsigned char)(group->next >> 8);
    rawGroup[2] = (unsigned char)(group->slot & 0xffu);
    rawGroup[3] = (unsigned char)(group->slot >> 8);
    rawGroup[4] = group->creatureType;
    rawGroup[5] = group->cells;
    rawGroup[6] = (unsigned char)(group->health[0] & 0xffu);
    rawGroup[7] = (unsigned char)(group->health[0] >> 8);
    rawGroup[14] = (unsigned char)(packed & 0xffu);
    rawGroup[15] = (unsigned char)(packed >> 8);
    things->rawThingData[THING_TYPE_GROUP] = rawGroup;
}

static int build_world(struct GameWorld_Compat* world)
{
    struct DungeonDatState_Compat* dungeon;
    struct DungeonThings_Compat* things;
    int i;

    memset(world, 0, sizeof(*world));
    if (!F0881_WORLD_InitDefault_Compat(world, 0xF0206u)) return 0;
    dungeon = (struct DungeonDatState_Compat*)calloc(1, sizeof(*dungeon));
    things = (struct DungeonThings_Compat*)calloc(1, sizeof(*things));
    if (!dungeon || !things) goto fail;

    dungeon->loaded = 1;
    dungeon->tilesLoaded = 1;
    dungeon->header.mapCount = 1;
    dungeon->dungeonColumnCount = 3;
    dungeon->columnsCumulativeSquareFirstThingCount =
        (unsigned short*)calloc(3, sizeof(unsigned short));
    dungeon->maps = (struct DungeonMapDesc_Compat*)calloc(1, sizeof(*dungeon->maps));
    dungeon->tiles = (struct DungeonMapTiles_Compat*)calloc(1, sizeof(*dungeon->tiles));
    if (!dungeon->maps || !dungeon->tiles ||
        !dungeon->columnsCumulativeSquareFirstThingCount) goto fail;
    dungeon->maps[0].width = 3;
    dungeon->maps[0].height = 3;
    dungeon->maps[0].creatureTypeCount = 1;
    dungeon->maps[0].allowedCreatureTypes[0] = 0;
    dungeon->tiles[0].squareCount = 9;
    dungeon->tiles[0].squareData = (unsigned char*)calloc(9, 1);
    if (!dungeon->tiles[0].squareData) goto fail;
    for (i = 0; i < 9; ++i) {
        dungeon->tiles[0].squareData[i] =
            (unsigned char)(DUNGEON_ELEMENT_CORRIDOR << 5);
    }
    dungeon->tiles[0].squareData[4] |= DUNGEON_SQUARE_MASK_THING_LIST;
    dungeon->columnsCumulativeSquareFirstThingCount[0] = 0;
    dungeon->columnsCumulativeSquareFirstThingCount[1] = 0;
    dungeon->columnsCumulativeSquareFirstThingCount[2] = 1;

    things->loaded = 1;
    things->squareFirstThingCount = 1;
    things->squareFirstThings = (unsigned short*)calloc(1, sizeof(unsigned short));
    things->groupCount = 1;
    things->thingCounts[THING_TYPE_GROUP] = 1;
    things->groups = (struct DungeonGroup_Compat*)calloc(1, sizeof(*things->groups));
    things->rawThingData[THING_TYPE_GROUP] = (unsigned char*)calloc(16, 1);
    if (!things->squareFirstThings || !things->groups ||
        !things->rawThingData[THING_TYPE_GROUP]) goto fail;
    things->squareFirstThings[0] = (unsigned short)(THING_TYPE_GROUP << 10);
    things->groups[0].next = THING_ENDOFLIST;
    things->groups[0].creatureType = 0;
    things->groups[0].count = 1;
    things->groups[0].cells = 0x04; /* creatures in cells 0 and 1 */
    things->groups[0].direction = 0;
    things->groups[0].behavior = DM1_BEHAVIOR_WANDER;
    things->groups[0].health[0] = 100;
    things->groups[0].health[1] = 100;
    authenticate_group_c04(things, &things->groups[0],
                           things->rawThingData[THING_TYPE_GROUP]);

    world->dungeon = dungeon;
    world->things = things;
    world->ownsDungeon = 1;
    world->party.mapIndex = 0;
    world->partyMapIndex = 0;
    world->newPartyMapIndex = -1;
    world->party.mapX = 1;
    world->party.mapY = 2;
    world->party.championCount = 1;
    world->party.champions[0].present = 1;
    world->party.champions[0].hp.current = 100;
    world->party.champions[0].hp.maximum = 100;
    world->party.champions[0].cell = 0;
    world->creatureAICount = 1;
    world->creatureAI[0].reserved0 = 0;
    world->creatureAI[0].stateKind = AI_STATE_WANDER;
    world->creatureAI[0].creatureType = 0;
    world->creatureAI[0].groupMapIndex = 0;
    world->creatureAI[0].groupMapX = 1;
    world->creatureAI[0].groupMapY = 1;
    world->creatureAI[0].groupCells = 0x04;
    return 1;

fail:
    if (dungeon) {
        if (dungeon->tiles) free(dungeon->tiles[0].squareData);
        free(dungeon->columnsCumulativeSquareFirstThingCount);
        free(dungeon->maps);
        free(dungeon->tiles);
    }
    if (things) {
        free(things->squareFirstThings);
        free(things->rawThingData[THING_TYPE_GROUP]);
        free(things->groups);
    }
    free(dungeon);
    free(things);
    return 0;
}

/* F0266 consumes a pending C14 before its C49 dispatch when a group
 * moves out of the projectile square. F0215 must free the native pool too,
 * so the next F0212 allocation can reuse the same runtime/source index.
 * The associated Rock must retain its actual impact-square floor owner. */
static int test_f0266_retires_raw_c14_before_same_slot_reuse(void)
{
    struct GameWorld_Compat world;
    struct ProjectileCreateInput_Compat input;
    struct TimelineEvent_Compat reaction;
    struct TickResult_Compat result;
    unsigned char payload[4];
    unsigned char* raw;
    int slot = -1;
    int ok = 0;
    int i;

    if (!build_world(&world)) return 0;
    {
        unsigned short* sft = realloc(world.things->squareFirstThings,
                                     2 * sizeof(*sft));
        if (!sft) goto done;
        world.things->squareFirstThings = sft;
        world.things->squareFirstThingCount = 2;
        world.dungeon->header.squareFirstThingCount = 2;
        /* F0163 needs spare capacity for a newly flagged destination.
         * This NONE slot owns no square: the single compact source list
         * and its genuine column bases remain [0,0,1]. */
        sft[1] = THING_NONE;
    }
    world.things->projectileCount = 1;
    world.things->thingCounts[THING_TYPE_PROJECTILE] = 1;
    world.things->projectiles = calloc(1, sizeof(*world.things->projectiles));
    world.things->rawThingData[THING_TYPE_PROJECTILE] = calloc(8, 1);
    world.things->weaponCount = 2;
    world.things->thingCounts[THING_TYPE_WEAPON] = 2;
    world.things->weapons = calloc(2, sizeof(*world.things->weapons));
    world.things->rawThingData[THING_TYPE_WEAPON] = calloc(8, 1);
    if (!world.things->projectiles ||
        !world.things->rawThingData[THING_TYPE_PROJECTILE] ||
        !world.things->weapons ||
        !world.things->rawThingData[THING_TYPE_WEAPON]) goto done;
    /* Centered Wizard Eye, one genuine north exit: the C29 danger move
     * must reach F0266 before F0206 turns and before its C49 is due. */
    world.gameTick = world.timeline.nowTick = 101;
    for (i = 0; i < 9; ++i)
        world.dungeon->tiles[0].squareData[i] = DUNGEON_ELEMENT_WALL << 5;
    world.dungeon->tiles[0].squareData[3] = DUNGEON_ELEMENT_CORRIDOR << 5;
    world.dungeon->tiles[0].squareData[4] =
        (DUNGEON_ELEMENT_CORRIDOR << 5) | DUNGEON_SQUARE_MASK_THING_LIST;
    world.party.mapX = world.party.mapY = 2;
    world.dungeon->maps[0].allowedCreatureTypes[0] = CREATURE_TYPE_WIZARD_EYE;
    world.things->groups[0].creatureType = CREATURE_TYPE_WIZARD_EYE;
    world.things->groups[0].count = 0;
    world.things->groups[0].slot = THING_ENDOFLIST;
    for (i = 1; i < 4; ++i) world.things->groups[0].health[i] = 0;
    world.things->groups[0].cells = 0xff;
    world.things->groups[0].behavior = DM1_BEHAVIOR_ATTACK;
    authenticate_group_c04(world.things, &world.things->groups[0],
                           world.things->rawThingData[THING_TYPE_GROUP]);
    /* F0881/F0196 initializes every ACTIVE_GROUP identity to -1.
     * Publish this fixture's actual C04 owner, as F0183 does at admission. */
    world.creatureAI[0].reserved0 = 0;
    world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    world.creatureAI[0].creatureType = CREATURE_TYPE_WIZARD_EYE;
    world.creatureAI[0].groupCells = 0xff;
    world.creatureAI[0].groupDirection = 0;
    world.pc34ActiveGroupSourceCount = 1;
    world.pc34ActiveGroupDirections[0] = 0;
    world.pc34ActiveGroupHistory[0].valid = 1;
    world.pc34ActiveGroupHistory[0].groupThingIndex = 0;
    world.pc34ActiveGroupHistory[0].priorMapX = 2;
    world.pc34ActiveGroupHistory[0].priorMapY = 1;
    F0730_COMBAT_RngInit_Compat(&world.masterRng, 1u);
    raw = world.things->rawThingData[THING_TYPE_PROJECTILE];
    raw[0] = raw[1] = 0xff;
    world.things->projectiles[0].next = THING_NONE;
    for (i = 0; i < 2; ++i) {
        unsigned char* weapon = world.things->rawThingData[THING_TYPE_WEAPON] + i * 4;
        world.things->weapons[i].next = THING_ENDOFLIST;
        world.things->weapons[i].type = 30; /* Original Rock, not a sharp weapon. */
        weapon[0] = 0xfe; weapon[1] = 0xff; weapon[2] = 30;
    }
    memset(&input, 0, sizeof(input));
    input.category = PROJECTILE_CATEGORY_KINETIC;
    input.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    input.ownerKind = PROJECTILE_OWNER_CHAMPION;
    input.ownerIndex = 0;
    input.mapIndex = 0;
    input.mapX = 1; input.mapY = 1; input.cell = 2;
    input.direction = 0;
    input.kineticEnergy = 12; input.attack = 1; input.stepEnergy = 4;
    input.currentTick = (int)world.gameTick;
    input.associatedThing = THING_TYPE_WEAPON << 10;
    if (!expect(F0212_ORCH_CreateSourceProjectile_Compat(&world, &input, &slot) &&
                slot == 0 && F0890g_ORCH_ValidateF0218ImpactOwner_Compat(&world, slot),
                "F0212 creates actual native C14/SFT/C49 owner before F0266")) goto done;
    if (!expect(!(world.dungeon->tiles[0].squareData[3] &
                   DUNGEON_SQUARE_MASK_THING_LIST) &&
                world.things->squareFirstThingCount == 2 &&
                world.things->squareFirstThings[1] == THING_NONE &&
                F0511_DUNGEON_GetSquareFirstThing_Compat(
                    world.dungeon, world.things, 0, 1, 0) == THING_ENDOFLIST &&
                world.things->squareFirstThings[0] == (THING_TYPE_GROUP << 10),
                "empty north tile has no SFT owner; next compact list belongs to source group")) goto done;
    memcpy(payload, raw + 2, sizeof(payload));
    memset(&reaction, 0, sizeof(reaction));
    memset(&result, 0, sizeof(result));
    reaction.kind = TIMELINE_EVENT_CREATURE_REACTION;
    reaction.fireAtTick = world.gameTick;
    reaction.mapIndex = 0; reaction.mapX = 1; reaction.mapY = 1;
    reaction.aux0 = 0; reaction.aux1 = CREATURE_TYPE_WIZARD_EYE;
    reaction.aux2 = DM1_EVENT_REACTION_DANGER_ON_SQUARE;
    reaction.aux4 = 0x100;
    if (!expect(F0721_TIMELINE_Schedule_Compat(&world.timeline, &reaction) &&
                F0887_ORCH_DispatchTimelineEvents_Compat(&world, &result) &&
                world.creatureAI[0].groupMapX == 1 &&
                world.creatureAI[0].groupMapY == 0,
                "real C29 group movement consumes its pending source C14 through F0266")) goto done;
    if (!expect(world.projectiles.count == 0 && world.projectiles.entries[0].reserved3 == 0 &&
                world.things->projectiles[0].next == THING_NONE &&
                raw[0] == 0xff && raw[1] == 0xff &&
                world.things->projectiles[0].eventIndex == 0xffffu &&
                raw[6] == 0xff && raw[7] == 0xff &&
                memcmp(payload, raw + 2, sizeof(payload)) == 0,
                "F0266/F0215 retire raw and decoded C14 without changing Slot/energy/attack")) goto done;
    for (i = 0; i < world.timeline.count; ++i)
        if (!expect(world.timeline.events[i].kind != TIMELINE_EVENT_PROJECTILE_MOVE,
                    "F0214 removes the exact retired projectile C49")) goto done;
    for (i = 0; i < world.things->squareFirstThingCount; ++i) {
        unsigned short thing = world.things->squareFirstThings[i];
        int remaining = 32;
        while (thing != THING_ENDOFLIST && thing != THING_NONE && remaining-- > 0) {
            if (!expect(THING_GET_TYPE(thing) != THING_TYPE_PROJECTILE,
                        "retired C14 has no remaining physical square owner")) goto done;
            thing = F0512_DUNGEON_GetThingNext_Compat(world.things, thing);
        }
        if (!expect(remaining > 0, "physical square chains remain finite after F0266")) goto done;
    }
    /* PROJEXPL.C F0217:607-608 -> F0215:248-260 moves the ordinary
     * associated Rock onto the impact square, not the group's destination. */
    if (!expect(F0511_DUNGEON_GetSquareFirstThing_Compat(
                    world.dungeon, world.things, 0, 1, 1) ==
                    ((2u << 14) | (THING_TYPE_WEAPON << 10)) &&
                world.things->weapons[0].next == THING_ENDOFLIST &&
                world.things->rawThingData[THING_TYPE_WEAPON][0] == 0xfe &&
                world.things->rawThingData[THING_TYPE_WEAPON][1] == 0xff &&
                world.things->groups[0].slot == THING_ENDOFLIST &&
                F0511_DUNGEON_GetSquareFirstThing_Compat(
                    world.dungeon, world.things, 0, 1, 0) ==
                    (THING_TYPE_GROUP << 10),
                "F0215 preserves Rock floor ownership on the actual impact square")) goto done;
    input.associatedThing = (THING_TYPE_WEAPON << 10) | 1;
    input.mapX = 1; input.mapY = 1;
    slot = -1;
    if (!expect(F0212_ORCH_CreateSourceProjectile_Compat(&world, &input, &slot) &&
                slot == 0 && world.projectiles.count == 1 &&
                world.projectiles.entries[0].reserved3 != 0 &&
                world.things->projectiles[0].slot == input.associatedThing &&
                raw[2] == (unsigned char)input.associatedThing &&
                raw[3] == (unsigned char)(input.associatedThing >> 8) &&
                F0890g_ORCH_ValidateF0218ImpactOwner_Compat(&world, slot),
                "next F0212 reuses the same physical C14/runtime slot with a fresh C49")) goto done;
    ok = 1;
done:
    F0883_WORLD_Free_Compat(&world);
    return ok;
}

static int test_f0206_rng_direction_adapter(void)
{
    struct DM1ActiveGroup_Compat activeGroup;
    struct DM1ActiveGroup_Compat expectedGroup;
    struct RngState_Compat rng;
    struct RngState_Compat expectedRng;
    int ok = 1;

    memset(&activeGroup, 0, sizeof(activeGroup));
    memset(&expectedGroup, 0, sizeof(expectedGroup));
    F0730_COMBAT_RngInit_Compat(&rng, 0x1234u);
    F0730_COMBAT_RngInit_Compat(&expectedRng, 0x1234u);
    /* GROUP.C F0206 visits index one first, consumes M005_RANDOM(2), then
     * always applies F0205 to index zero. Derive the expected receipt with
     * the single-creature source primitive so iteration/order drift is seen. */
    if (F0732_COMBAT_RngRandom_Compat(&expectedRng, 2) != 0) {
        ok &= expect(F0817b_DM1_GROUP_SetCreatureDirectionWithRng_Compat(
                         &expectedGroup, 1, 1, DM1_SIZE_QUARTER_SQUARE,
                         1, &expectedRng) == 1,
                     "F0206 expected high slot accepts F0205");
    }
    ok &= expect(F0817b_DM1_GROUP_SetCreatureDirectionWithRng_Compat(
                     &expectedGroup, 1, 0, DM1_SIZE_QUARTER_SQUARE,
                     1, &expectedRng) == 1,
                 "F0206 expected low slot accepts F0205");
    ok &= expect(F0817a_DM1_GROUP_SetGroupDirectionsWithRng_Compat(
                     &activeGroup, 1, DM1_SIZE_QUARTER_SQUARE, 1, &rng) == 1,
                 "F0206 accepts two quarter-square creatures");
    ok &= expect(activeGroup.directions == expectedGroup.directions,
                 "F0206 preserves source high-to-low packed direction order");
    ok &= expect(rng.seed == expectedRng.seed,
                 "F0206 consumes exactly the source RNG sequence");

    memset(&activeGroup, 0, sizeof(activeGroup));
    F0730_COMBAT_RngInit_Compat(&rng, 7u);
    ok &= expect(F0817a_DM1_GROUP_SetGroupDirectionsWithRng_Compat(
                     &activeGroup, 3, DM1_SIZE_HALF_SQUARE, 1, &rng) == 1,
                 "F0206 accepts a two-creature half-square group");
    ok &= expect((activeGroup.directions & 0x0fu) == 0x0fu,
                 "F0205 writes the paired half-square direction atomically");
    return ok ? 0 : 1;
}

static int test_f0231_c31_reaction_requires_raw_c04_sft_owner(void)
{
    struct GameWorld_Compat world;
    unsigned char* raw;
    int ok = 1;

    if (!build_world(&world)) return 1;
    raw = world.things->rawThingData[THING_TYPE_GROUP];
    ok &= expect(F0890b_ORCH_AdmitF0231ReactionSource_Compat(
                     &world, 0, 0, 1, 1) == 1,
                 "F0231 C31 admits an active raw C04/SFT group owner");
    raw[4] = 1; /* decoded group remains type 0: source identity drift. */
    ok &= expect(F0890b_ORCH_AdmitF0231ReactionSource_Compat(
                     &world, 0, 0, 1, 1) == 0,
                 "F0231 C31 rejects raw C04 creature-type drift");
    F0883_WORLD_Free_Compat(&world);
    return ok ? 0 : 1;
}

static int test_m10_c38_preserves_packed_active_group_directions(void)
{
    struct GameWorld_Compat world;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    struct TimelineEvent_Compat event;
    int ok = 1;

    if (!build_world(&world)) return 1;
    /* ReDMCSB GROUP.C F0209 consumes ACTIVE_GROUP::Directions for each C38
     * creature event.  It must not rebuild the value from the two-bit raw
     * GROUP.Direction when a live active group already owns all four slots. */
    world.things->groups[0].behavior = DM1_BEHAVIOR_ATTACK;
    world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    world.creatureAI[0].groupDirection = 0x3a;
    world.pc34ActiveGroupSourceCount = 1;
    world.pc34ActiveGroupDirections[0] = 0x3a;
    world.things->groups[0].direction = 2;
    authenticate_group_c04(world.things, &world.things->groups[0],
                           world.things->rawThingData[THING_TYPE_GROUP]);
    F0730_COMBAT_RngInit_Compat(&world.masterRng, 1u);
    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    memset(&event, 0, sizeof(event));
    event.kind = TIMELINE_EVENT_CREATURE_REACTION;
    event.fireAtTick = world.gameTick;
    event.mapIndex = 0;
    event.mapX = 1;
    event.mapY = 1;
    event.aux0 = 0;
    event.aux1 = 0;
    event.aux2 = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0;
    ok &= expect(F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) == 1,
                 "schedule C38 against packed active directions");
    ok &= expect(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK,
                 "dispatch C38 against packed active directions");
    ok &= expect(world.creatureAI[0].groupDirection == 0x3a,
                 "M10 C38 preserves all ACTIVE_GROUP direction slots");
    ok &= expect(world.things->groups[0].direction == 2,
                 "raw GROUP direction remains the low packed slot");
    ok &= expect(world.pc34ActiveGroupDirections[0] == 0x3a,
                 "M10 C38 retains the authenticated packed direction receipt");
    F0883_WORLD_Free_Compat(&world);
    return ok ? 0 : 1;
}

/* ReDMCSB GROUP.C F0209 sends a danger reaction through F0267 after its
 * direction decision.  C37 has a separate tick path; this locks the missing
 * C29 physical relink without involving spell or action-menu state. */
static int test_m10_c29_reaction_moves_group_through_f0267(int useAdmission)
{
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    struct DungeonGroup_Compat groups[1];
    struct TimelineEvent_Compat reaction;
    struct TickResult_Compat result;
    unsigned char squareData[9];
    unsigned char rawGroup[16];
    unsigned short squareFirstThings[2];
    unsigned short columnsCumulativeSquareFirstThingCount[3];
    int i;
    int multi = useAdmission == 3;

    memset(&world, 0, sizeof(world));
    memset(&things, 0, sizeof(things));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(maps, 0, sizeof(maps));
    memset(tiles, 0, sizeof(tiles));
    memset(groups, 0, sizeof(groups));
    memset(squareFirstThings, 0xff, sizeof(squareFirstThings));
    memset(columnsCumulativeSquareFirstThingCount, 0,
           sizeof(columnsCumulativeSquareFirstThingCount));
    for (i = 0; i < 9; ++i) {
        squareData[i] = (unsigned char)(DUNGEON_ELEMENT_WALL << 5);
    }
    /* List ordinals are north square first, then source square. */
    squareData[3] = (unsigned char)((DUNGEON_ELEMENT_CORRIDOR << 5) |
                                    DUNGEON_SQUARE_MASK_THING_LIST);
    squareData[4] = (unsigned char)((DUNGEON_ELEMENT_CORRIDOR << 5) |
                                    DUNGEON_SQUARE_MASK_THING_LIST);
    squareFirstThings[0] = THING_ENDOFLIST;
    squareFirstThings[1] = (unsigned short)(THING_TYPE_GROUP << 10);

    dungeon.loaded = 1;
    dungeon.tilesLoaded = 1;
    dungeon.header.mapCount = 1;
    dungeon.header.squareFirstThingCount = 2;
    dungeon.dungeonColumnCount = 3;
    dungeon.columnsCumulativeSquareFirstThingCount =
        columnsCumulativeSquareFirstThingCount;
    columnsCumulativeSquareFirstThingCount[0] = 0;
    columnsCumulativeSquareFirstThingCount[1] = 0;
    columnsCumulativeSquareFirstThingCount[2] = 2;
    dungeon.maps = maps;
    dungeon.tiles = tiles;
    maps[0].width = 3;
    maps[0].height = 3;
    tiles[0].squareData = squareData;
    tiles[0].squareCount = 9;
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 2;
    things.groups = groups;
    things.groupCount = 1;
    things.thingCounts[THING_TYPE_GROUP] = 1;
    groups[0].next = THING_ENDOFLIST;
    groups[0].creatureType = CREATURE_TYPE_WIZARD_EYE;
    groups[0].count = multi ? 3 : 0;
    for (i = 0; i <= groups[0].count; ++i) groups[0].health[i] = 100;
    groups[0].cells = multi ? 0xe4 : 0xff;
    groups[0].direction = multi ? 2 : 0;
    groups[0].behavior = DM1_BEHAVIOR_ATTACK;
    authenticate_group_c04(&things, &groups[0], rawGroup);
    world.dungeon = &dungeon;
    world.things = &things;
    world.newPartyMapIndex = -1;
    world.gameTick = 101;
    world.timeline.nowTick = 101;
    world.party.mapIndex = 0;
    world.partyMapIndex = 0;
    world.party.mapX = 2;
    world.party.mapY = 2;
    if (useAdmission && !multi) {
        /* Exercise the runtime publisher, not hand-written sidecar receipts.
         * F0195/F0183 must admit a group usable by the subsequent F0209. */
        if (!expect(F0195_DM1_GROUP_AddAllActiveGroups_Compat(&world) == 1,
                    "F0195 admits corridor group for live reactions")) return 1;
        if (useAdmission == 2) {
            uint32_t seedBefore = world.masterRng.seed;
            world.gameTick = world.timeline.nowTick = 102;
            memset(&result, 0, sizeof(result));
            if (!F0887_ORCH_DispatchTimelineEvents_Compat(&world, &result)) return 1;
            return expect(world.masterRng.seed != seedBefore,
                          "natural first C37 reaches F0209 RNG consumer") ? 0 : 1;
        }
        /* Isolate the two explicitly scheduled C29/C37 decisions below. */
        memset(&world.timeline, 0, sizeof(world.timeline));
        world.timeline.nowTick = world.gameTick;
    } else {
        world.creatureAICount = 1;
        world.creatureAI[0].stateKind = AI_STATE_ATTACK;
        world.creatureAI[0].reserved0 = 0;
        world.creatureAI[0].creatureType = groups[0].creatureType;
        world.creatureAI[0].groupMapIndex = 0;
        world.creatureAI[0].groupMapX = 1;
        world.creatureAI[0].groupMapY = 1;
        world.creatureAI[0].groupCells = groups[0].cells;
        /* F0227/F0228 admission authenticates the low direction against
         * both raw C04 and the packed ACTIVE_GROUP receipt. */
        world.creatureAI[0].groupDirection = multi ? 0xaa : groups[0].direction;
        world.creatureAI[0].lastSeenPartyTick = 0;
        /* Hand-published context retained as an independent baseline. */
        world.pc34ActiveGroupSourceCount = 1;
        world.pc34ActiveGroupDirections[0] = multi ? 0xaa : groups[0].direction;
        world.pc34ActiveGroupHistory[0].valid = 1;
        world.pc34ActiveGroupHistory[0].groupThingIndex = 0;
        world.pc34ActiveGroupHistory[0].priorMapX = 2;
        world.pc34ActiveGroupHistory[0].priorMapY = 1;
        world.pc34ActiveGroupHistory[0].lastMoveTime = 0;
    }
    F0730_COMBAT_RngInit_Compat(&world.masterRng, 1u);

    memset(&reaction, 0, sizeof(reaction));
    reaction.kind = TIMELINE_EVENT_CREATURE_REACTION;
    reaction.fireAtTick = world.gameTick;
    reaction.mapIndex = 0;
    reaction.mapX = 1;
    reaction.mapY = 1;
    reaction.aux0 = 0;
    reaction.aux1 = groups[0].creatureType;
    reaction.aux2 = DM1_EVENT_REACTION_DANGER_ON_SQUARE;
    reaction.aux3 = 7;
    reaction.aux4 = 0x100;
    {
        struct TimelineEvent_Compat old = reaction;
        old.fireAtTick = 10000u;
        old.aux2 = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
        if (!F0721_TIMELINE_Schedule_Compat(&world.timeline, &old)) return 1;
        old.mapIndex = 1;
        if (!F0721_TIMELINE_Schedule_Compat(&world.timeline, &old)) return 1;
        old.mapIndex = 0;
        old.kind = TIMELINE_EVENT_PLAY_SOUND;
        if (!F0721_TIMELINE_Schedule_Compat(&world.timeline, &old)) return 1;
    }
    if (!F0721_TIMELINE_Schedule_Compat(&world.timeline, &reaction)) return 1;
    {
        struct RngState_Compat expectedRng = world.masterRng;
        struct DM1CreatureInfo_Compat info;
        struct DM1ActiveGroup_Compat expectedActive;
        DM1_V1_F0179_CreatureAspectUpdateReceipt_PC34 aspect;
        struct DM1GroupAddEventPlan_Compat plan;
        int primary, secondary, direction, delay, i, continuations = 0, controls = 0;
        memset(&expectedActive, 0, sizeof(expectedActive));
        expectedActive.groupThingIndex = 0;
        expectedActive.cells = groups[0].cells;
        expectedActive.directions = world.pc34ActiveGroupDirections[0];
        if (!F0890d_ORCH_GetCreatureInfoForWorld_Compat(&world, groups[0].creatureType, &info) ||
            !F0228_DM1_GROUP_GetDirectionsWhereDestinationIsVisibleFromSource_Compat(
                1, 1, 2, 2, &expectedRng, &primary, &secondary)) return 1;
        /* The native corridor has only its north exit. The prior square
         * is east, so testing east still consumes the original avoid draw. */
        direction = (int)F0732_COMBAT_RngRandom_Compat(&expectedRng, 4);
        while (direction != 0) {
            if (direction == 1) (void)F0732_COMBAT_RngRandom_Compat(&expectedRng, 4);
            direction = (direction + 1) & 3;
        }
        if (multi) {
            uint32_t beforeTurn = expectedRng.seed;
            if (!expect((info.attributes & DM1_ATTR_SIZE_MASK) == DM1_SIZE_QUARTER_SQUARE,
                        "C29 multi-group uses genuine quarter-square creature metadata")) return 1;
            /* Independent GROUP.C F0206:1638-1644 / F0205:1606-1612
             * clone: descending slot gates, then opposite-turn RANDOM65536.
             * These draws must occur BEFORE movement-delay RANDOM4. */
            for (i = groups[0].count; i >= 0; --i) {
                int turn = 0;
                if (i && F0732_COMBAT_RngRandom_Compat(&expectedRng, 2) == 0) continue;
                if ((((expectedActive.directions >> (i * 2)) & 3) - turn + 4) % 4 == 2)
                    turn = ((int)F0732_COMBAT_RngRandom_Compat(&expectedRng, 65536) & 2) + 1;
                expectedActive.directions =
                    (expectedActive.directions & ~(3 << (i * 2))) | (turn << (i * 2));
            }
            if (!expect(expectedRng.seed != beforeTurn,
                        "C29 multi-group source turn actually consumes RNG before delay")) return 1;
        }
        /* The centered single-creature controls need no F0206 RNG. */
        delay = (int)F0732_COMBAT_RngRandom_Compat(&expectedRng, 4) + info.movementTicks - 1;
        if (delay < 1) delay = 1;
        if (!F0179_DM1_GROUP_GetCreatureAspectUpdateTime_Compat(
                &expectedActive, &groups[0], &info, -1, 0, 101u,
                &expectedRng, &aspect) || !aspect.valid ||
            !F0208_DM1_GROUP_BuildAddEventPlan_Compat(
                DM1_EVENT_UPDATE_BEHAVIOR_GROUP, 101u + delay + 7u,
                aspect.next_update_time, &plan)) return 1;
        memset(&result, 0, sizeof(result));
        if (!F0887_ORCH_DispatchTimelineEvents_Compat(&world, &result)) return 1;
        for (i = 0; i < world.timeline.count; ++i) {
            const struct TimelineEvent_Compat* next = &world.timeline.events[i];
            if (next->fireAtTick == 10000u &&
                (next->mapIndex == 1 || next->kind == TIMELINE_EVENT_PLAY_SOUND)) {
                ++controls;
                continue;
            }
            if (multi && !(next->kind == TIMELINE_EVENT_CREATURE_REACTION &&
                           next->aux2 == plan.eventType && next->fireAtTick == plan.mapTime &&
                           next->aux3 == (int)plan.ticks)) {
                fprintf(stderr, "C29 multi actual kind%d type%d when%u ticks%d dirs%02x rng%08x expected type%d when%u ticks%u dirs%02x rng%08x\n",
                        next->kind, next->aux2, next->fireAtTick, next->aux3,
                        world.pc34ActiveGroupDirections[0], world.masterRng.seed,
                        plan.eventType, plan.mapTime, plan.ticks,
                        expectedActive.directions, expectedRng.seed);
            }
            if (!expect(next->kind == TIMELINE_EVENT_CREATURE_REACTION &&
                        next->mapIndex == 0 && next->mapX == 1 && next->mapY == 0 &&
                        next->aux0 == 0 && next->aux1 == groups[0].creatureType &&
                        next->aux2 == plan.eventType && next->fireAtTick == plan.mapTime &&
                        next->aux3 == (int)plan.ticks && (next->aux4 & 0x100),
                        "C29 publishes source F0208 continuation with exact native seven-tick delay")) return 1;
            ++continuations;
        }
        if (!expect(world.pc34ActiveGroupDirections[0] == expectedActive.directions,
                    "C29 packed turn matches independent source slot gates and opposite-turn draws") ||
            !expect(continuations == 1 && controls == 2 && world.timeline.count == 3,
                    "C29 F0182 removes old-square family and preserves other-map and non-group events") ||
            !expect(world.masterRng.seed == expectedRng.seed,
                    "C29 source-clone RNG follows direction, physical move/turn, delay and F0179")) return 1;
    }

    if (!(expect(world.creatureAI[0].groupMapX == 1 &&
                  world.creatureAI[0].groupMapY == 0,
                  "C29 moves the live group through F0267") &&
           expect(world.pc34ActiveGroupHistory[0].priorMapX == 1 &&
                  world.pc34ActiveGroupHistory[0].priorMapY == 1 &&
                  world.pc34ActiveGroupHistory[0].lastMoveTime == 101,
                  "successful F0209 move commits its source square and time") &&
           expect(groups[0].behavior == DM1_BEHAVIOR_APPROACH,
                  "C29 keeps the source-selected approach behavior") &&
           expect(squareFirstThings[0] == (unsigned short)(THING_TYPE_GROUP << 10) &&
                  squareFirstThings[1] == THING_ENDOFLIST,
                  "C29 relinks source and destination square chains"))) return 1;

    if (multi) return 0;

    /* A subsequent C37 event must update history from the new source,
     * not keep the original fixture coordinates. The only exit is south. */
    memset(&world.timeline, 0, sizeof(world.timeline));
    world.gameTick = world.timeline.nowTick = 201;
    reaction.fireAtTick = 201;
    reaction.mapY = 0;
    reaction.aux2 = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    /* Native EVENT.C.Ticks is zero, independent of its absolute deadline. */
    reaction.aux3 = 0;
    reaction.aux4 = 0x100;
    if (!F0721_TIMELINE_Schedule_Compat(&world.timeline, &reaction)) return 1;
    memset(&result, 0, sizeof(result));
    if (!F0887_ORCH_DispatchTimelineEvents_Compat(&world, &result)) return 1;
    /* GROUP.C:2449-2467 has one F0208 continuation, not a copied C37
     * movement retry plus another behavior event. F0208:1820-1834 may
     * publish C32 first; its C.Ticks retains the later behavior deadline. */
    if (!expect(world.timeline.count == 1,
                "C37 physical move publishes exactly one source continuation")) return 1;
    {
        const struct TimelineEvent_Compat* next = &world.timeline.events[0];
        struct DM1CreatureInfo_Compat info;
        uint32_t behaviorTime;
        if (!F0890d_ORCH_GetCreatureInfoForWorld_Compat(
                &world, groups[0].creatureType, &info)) return 1;
        if (!expect(next->kind == TIMELINE_EVENT_CREATURE_REACTION &&
                    next->mapIndex == 0 && next->mapX == 1 && next->mapY == 1 &&
                    next->aux0 == 0 && next->aux1 == groups[0].creatureType &&
                    (next->aux2 == DM1_EVENT_UPDATE_ASPECT_GROUP ||
                     next->aux2 == DM1_EVENT_UPDATE_BEHAVIOR_GROUP) &&
                    (next->aux4 & 0x100) && next->aux3 >= 0,
                    "single C37 continuation owns moved C04 and native C.Ticks")) return 1;
        behaviorTime = next->fireAtTick +
            (next->aux2 == DM1_EVENT_UPDATE_ASPECT_GROUP ? (uint32_t)next->aux3 : 0u);
        /* GROUP.C:2449 adds max(1, RANDOM(4)+MovementTicks-1). This
         * source range allows every genuine draw without fixing AI RNG. */
        if (!expect(behaviorTime >= 201u + (uint32_t)(info.movementTicks > 1 ? info.movementTicks - 1 : 1) &&
                    behaviorTime <= 201u + (uint32_t)(info.movementTicks + 2),
                    "C37 continuation preserves source randomized movement deadline")) return 1;
    }
    return expect(world.creatureAI[0].groupMapX == 1 &&
                  world.creatureAI[0].groupMapY == 1,
                  "second F0209 event returns through the sole open exit") &&
           expect(world.pc34ActiveGroupHistory[0].priorMapX == 1 &&
                  world.pc34ActiveGroupHistory[0].priorMapY == 0 &&
                  world.pc34ActiveGroupHistory[0].lastMoveTime == 201,
                  "second physical move replaces prior square and time") ? 0 : 1;
}

/* GROUP.C F0209 ignores an off-party-map C29 before looking up the raw C04
 * owner. The live queue must consume it without inventing state or a retry. */
static int test_m10_off_party_map_c29_is_consumed_without_group_mutation(void)
{
    struct GameWorld_Compat world;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    struct TimelineEvent_Compat event;
    unsigned char rawBefore[16];
    int ok = 1;

    if (!build_world(&world)) return 1;
    world.pc34ActiveGroupSourceCount = 1;
    world.pc34ActiveGroupDirections[0] = world.things->groups[0].direction;
    memcpy(rawBefore, world.things->rawThingData[THING_TYPE_GROUP],
           sizeof(rawBefore));
    world.party.mapIndex = 1;
    world.partyMapIndex = 1;
    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    memset(&event, 0, sizeof(event));
    event.kind = TIMELINE_EVENT_CREATURE_REACTION;
    event.fireAtTick = world.gameTick;
    event.mapIndex = 0;
    event.mapX = 1;
    event.mapY = 1;
    event.aux0 = 0;
    event.aux1 = world.things->groups[0].creatureType;
    event.aux2 = DM1_EVENT_REACTION_DANGER_ON_SQUARE;
    ok &= expect(F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) == 1,
                 "schedule off-party-map C29");
    ok &= expect(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK,
                 "dispatch off-party-map C29");
    ok &= expect(world.creatureAI[0].groupMapIndex == 0 &&
                     world.creatureAI[0].groupMapX == 1 &&
                     world.creatureAI[0].groupMapY == 1,
                 "off-party-map C29 leaves active-group position untouched");
    ok &= expect(memcmp(rawBefore, world.things->rawThingData[THING_TYPE_GROUP],
                        sizeof(rawBefore)) == 0,
                 "off-party-map C29 does not mutate raw C04");
    ok &= expect(world.timeline.count == 0,
                 "off-party-map C29 does not synthesize a follow-up event");
    F0883_WORLD_Free_Compat(&world);
    return ok ? 0 : 1;
}

static int test_m10_c38_turns_before_attack(void)
{
    struct GameWorld_Compat world;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    struct TimelineEvent_Compat event;
    int i;
    int sawRetry = 0;
    int ok = 1;

    if (!build_world(&world)) return 1;
    world.things->groups[0].count = 0;
    world.things->groups[0].cells = RUNTIME_GROUP_CELLS_SINGLE_CENTERED;
    world.things->groups[0].behavior = DM1_BEHAVIOR_ATTACK;
    world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    world.creatureAI[0].groupDirection = 0; /* north; party is south */
    world.creatureAI[0].aspect[1] = 0x44;
    world.creatureAI[0].aspect[2] = 0x21;
    world.creatureAI[0].aspect[3] = 0x63;
    world.pc34ActiveGroupSourceCount = 1;
    world.pc34ActiveGroupDirections[0] = 0;
    /* The current M10 F0200 visibility bridge reads raw C04 facing, while
     * C38 must consume the already-live ACTIVE_GROUP slot. */
    world.things->groups[0].direction = 2;
    authenticate_group_c04(world.things, &world.things->groups[0],
                           world.things->rawThingData[THING_TYPE_GROUP]);
    F0730_COMBAT_RngInit_Compat(&world.masterRng, 2u);
    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    memset(&event, 0, sizeof(event));
    event.kind = TIMELINE_EVENT_CREATURE_REACTION;
    event.fireAtTick = world.gameTick;
    event.mapIndex = 0;
    event.mapX = 1;
    event.mapY = 1;
    event.aux0 = 0;
    event.aux1 = 0;
    event.aux2 = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0;
    ok &= expect(F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) == 1,
                 "schedule misfacing C38 creature");
    ok &= expect(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK,
                 "dispatch misfacing C38 creature");
    ok &= expect((world.creatureAI[0].groupDirection & 0x03) != 0 &&
                 (world.creatureAI[0].groupDirection & 0x03) != 2,
                 "F0205 takes one intermediate step for an opposite turn");
    ok &= expect((world.creatureAI[0].aspect[0] & 0x80) == 0,
                 "misfacing C38 does not begin an attack");
    ok &= expect(world.creatureAI[0].aspect[1] == 0x44 &&
                 world.creatureAI[0].aspect[2] == 0x21 &&
                 world.creatureAI[0].aspect[3] == 0x63,
                 "single-creature C38 preserves other aspect slots across byte/int adapters");
    for (i = 0; i < world.timeline.count; ++i) {
        if (world.timeline.events[i].kind == TIMELINE_EVENT_CREATURE_REACTION &&
            world.timeline.events[i].aux2 == DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0 &&
            world.timeline.events[i].fireAtTick == event.fireAtTick + 2u) {
            sawRetry = 1;
        }
    }
    ok &= expect(sawRetry, "F0209 queues the two-tick C38 facing retry");
    F0883_WORLD_Free_Compat(&world);
    return ok ? 0 : 1;
}

/* GROUP.C F0209 T0209044 applies F0205 to the concrete C38-C41 creature
 * slot, then puts the same event back two ticks later.  C29 remains a
 * separate no-op boundary: this regression covers no group relocation. */
static int test_m10_c39_to_c41_turn_their_own_packed_slots(void)
{
    int creatureIndex;
    int ok = 1;

    for (creatureIndex = 1; creatureIndex <= 3; ++creatureIndex) {
        struct GameWorld_Compat world;
        struct TickInput_Compat input;
        struct TickResult_Compat result;
        struct TimelineEvent_Compat event;
        int eventIndex;
        int sawRetry = 0;
        int slot;

        if (!build_world(&world)) return 1;
        world.things->groups[0].count = 3;
        world.things->groups[0].cells = 0x1b;
        world.things->groups[0].behavior = DM1_BEHAVIOR_ATTACK;
        world.things->groups[0].direction = 2;
        authenticate_group_c04(world.things, &world.things->groups[0],
                               world.things->rawThingData[THING_TYPE_GROUP]);
        world.creatureAI[0].stateKind = AI_STATE_ATTACK;
        world.creatureAI[0].groupDirection = 0;
        world.pc34ActiveGroupSourceCount = 1;
        world.pc34ActiveGroupDirections[0] = 0;
        F0730_COMBAT_RngInit_Compat(&world.masterRng,
                                    (uint32_t)(creatureIndex + 1));
        memset(&input, 0, sizeof(input));
        memset(&result, 0, sizeof(result));
        memset(&event, 0, sizeof(event));
        event.kind = TIMELINE_EVENT_CREATURE_REACTION;
        event.fireAtTick = world.gameTick;
        event.mapIndex = 0;
        event.mapX = 1;
        event.mapY = 1;
        event.aux0 = 0;
        event.aux1 = 0;
        event.aux2 = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0 + creatureIndex;

        ok &= expect(F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) == 1,
                     "schedule C39-C41 misfacing creature");
        ok &= expect(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK,
                     "dispatch C39-C41 misfacing creature");
        for (slot = 0; slot < 4; ++slot) {
            int direction = (world.pc34ActiveGroupDirections[0] >> (slot * 2)) & 3;
            if (slot == creatureIndex) {
                ok &= expect(direction != 0 && direction != 2,
                             "F0205 changes only the addressed opposite-facing slot");
            } else {
                ok &= expect(direction == 0,
                             "F0205 retains every other ACTIVE_GROUP direction slot");
            }
        }
        ok &= expect((world.creatureAI[0].aspect[creatureIndex] & 0x80) == 0,
                     "C39-C41 turn retry does not begin an attack");
        ok &= expect(world.creatureAI[0].groupMapX == 1 &&
                     world.creatureAI[0].groupMapY == 1,
                     "C39-C41 turn retry does not relocate the group");
        for (eventIndex = 0; eventIndex < world.timeline.count; ++eventIndex) {
            const struct TimelineEvent_Compat* pending =
                &world.timeline.events[eventIndex];
            if (pending->kind == TIMELINE_EVENT_CREATURE_REACTION &&
                pending->aux2 == event.aux2 &&
                pending->fireAtTick == event.fireAtTick + 2u) {
                sawRetry = 1;
            }
        }
        ok &= expect(sawRetry, "F0209 queues the matching C39-C41 facing retry");
        F0883_WORLD_Free_Compat(&world);
    }
    return ok ? 0 : 1;
}

/* ReDMCSB GROUP.C F0209:2402-2408 checks F0218 against the old packed
 * C04 cells before committing the deferred quarter-square cell change. */
static int test_m10_c38_checks_pending_projectile_before_cell_write(void)
{
    int seed;
    int lastCount = -1;
    int lastCells = -1;
    int lastProjectileNext = -1;
    int lastDirection = -1;
    int lastAspect = -1;
    int lastReaction = -1;

    for (seed = 1; seed <= 512; ++seed) {
        struct GameWorld_Compat world;
        struct TickInput_Compat input;
        struct TickResult_Compat result;
        struct TimelineEvent_Compat event;
        struct DungeonGroup_Compat* group;
        unsigned char* rawGroup;
        unsigned char* rawProjectile;
        int sawProjectileReaction = 0;
        int eventIndex;

        if (!build_world(&world)) return 1;
        world.things->projectiles = (struct DungeonProjectile_Compat*)calloc(
            1, sizeof(*world.things->projectiles));
        if (!world.things->projectiles) {
            F0883_WORLD_Free_Compat(&world);
            return 1;
        }
        rawGroup = (unsigned char*)calloc(16, 1);
        rawProjectile = (unsigned char*)calloc(8, 1);
        if (!rawGroup || !rawProjectile) {
            free(rawGroup);
            free(rawProjectile);
            F0883_WORLD_Free_Compat(&world);
            return 1;
        }
        world.things->projectileCount = 1;
        world.things->thingCounts[THING_TYPE_PROJECTILE] = 1;
        group = &world.things->groups[0];
        group->next = (unsigned short)((THING_TYPE_PROJECTILE << 10) | 0);
        group->slot = THING_ENDOFLIST;
        group->creatureType = CREATURE_TYPE_SCREAMER;
        group->count = 1;
        group->cells = 0x04; /* creature 0 north, creature 1 east */
        group->direction = 2;
        group->behavior = DM1_BEHAVIOR_ATTACK;
        group->health[0] = 200;
        group->health[1] = 200;
        world.things->projectiles[0].next = THING_ENDOFLIST;
        world.things->projectiles[0].slot = THING_ENDOFLIST;
        world.things->projectiles[0].attack = 255;
        world.things->projectiles[0].kineticEnergy = 255;
        /* F0209's F0218 pass admits only the loaded C04/C14 chain and its
         * live C14 runtime projection.  Keep the C49 event index in the raw
         * and decoded record so F0214 can remove it before F0190 mutates C04. */
        world.things->projectiles[0].eventIndex = 0;
        rawProjectile[0] = 0xff;
        rawProjectile[1] = 0xff;
        rawProjectile[2] = 0xff;
        rawProjectile[3] = 0xff;
        rawProjectile[4] = 255;
        rawProjectile[5] = 255;
        world.things->rawThingData[THING_TYPE_PROJECTILE] = rawProjectile;
        world.things->squareFirstThings[0] =
            (unsigned short)((THING_TYPE_GROUP << 10) | 0);
        authenticate_group_c04(world.things, group, rawGroup);
        world.projectiles.entries[0].slotIndex = 0;
        world.projectiles.entries[0].mapIndex = 0;
        world.projectiles.entries[0].mapX = 1;
        world.projectiles.entries[0].mapY = 1;
        world.projectiles.entries[0].cell = 0;
        world.projectiles.entries[0].reserved3 = 1;
        world.projectiles.count = 1;
        world.creatureAI[0].stateKind = AI_STATE_ATTACK;
        world.creatureAI[0].creatureType = CREATURE_TYPE_SCREAMER;
        world.creatureAI[0].groupCells = group->cells;
        world.creatureAI[0].groupDirection = 0x0E;
        world.pc34ActiveGroupSourceCount = 1;
        world.pc34ActiveGroupDirections[0] = 0x0E;
        world.creatureAI[0].aspect[0] = 0x11;
        world.creatureAI[0].aspect[1] = 0x44;
        F0730_COMBAT_RngInit_Compat(&world.masterRng, (uint32_t)seed);

        memset(&input, 0, sizeof(input));
        memset(&result, 0, sizeof(result));
        memset(&event, 0, sizeof(event));
        event.kind = TIMELINE_EVENT_PROJECTILE_MOVE;
        event.fireAtTick = world.gameTick + 100u;
        event.mapIndex = 0;
        event.mapX = 1;
        event.mapY = 1;
        event.cell = 0;
        event.aux0 = 0;
        if (!F0721_TIMELINE_Schedule_Compat(&world.timeline, &event)) {
            F0883_WORLD_Free_Compat(&world);
            return 1;
        }
        memset(&event, 0, sizeof(event));
        event.kind = TIMELINE_EVENT_CREATURE_REACTION;
        event.fireAtTick = world.gameTick;
        event.mapIndex = 0;
        event.mapX = 1;
        event.mapY = 1;
        event.aux0 = 0;
        event.aux1 = CREATURE_TYPE_SCREAMER;
        event.aux2 = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0;
        if (!F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) ||
            F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) != ORCH_OK) {
            F0883_WORLD_Free_Compat(&world);
            return 1;
        }

        for (eventIndex = 0; eventIndex < world.timeline.count; ++eventIndex) {
            const struct TimelineEvent_Compat* pending =
                &world.timeline.events[eventIndex];
            if (pending->kind == TIMELINE_EVENT_CREATURE_REACTION &&
                pending->aux0 == 0 &&
                pending->aux2 == DM1_EVENT_REACTION_HIT_BY_PROJECTILE) {
                sawProjectileReaction = 1;
                break;
            }
        }

        if (group->count == 0 && group->health[0] == 200 &&
            group->cells == 5 && world.creatureAI[0].groupCells == 5 &&
            (world.creatureAI[0].groupDirection & 0x03) == 3 &&
            group->direction == 3 && world.creatureAI[0].aspect[0] == 0x44 &&
            world.things->projectiles[0].next == THING_NONE &&
            world.things->projectiles[0].eventIndex == 0xFFFFu &&
            world.projectiles.entries[0].reserved3 == 0 &&
            sawProjectileReaction) {
            F0883_WORLD_Free_Compat(&world);
            return 0;
        }
        lastCount = (int)group->count;
        lastCells = (int)group->cells;
        lastProjectileNext = (int)world.things->projectiles[0].next;
        lastDirection = world.creatureAI[0].groupDirection;
        lastAspect = world.creatureAI[0].aspect[0];
        lastReaction = sawProjectileReaction;
        F0883_WORLD_Free_Compat(&world);
    }
    fprintf(stderr, "FAIL: C38 pending projectile F0190 compaction (count=%d cells=%d direction=%d aspect=%d projectile-next=%d reaction=%d)\n",
            lastCount, lastCells, lastDirection, lastAspect,
            lastProjectileNext, lastReaction);
    return 1;
}

static int test_f0218_rejects_drifted_raw_c14_event_owner(void)
{
    struct GameWorld_Compat world;
    struct DungeonProjectile_Compat* projectile;
    unsigned char* rawProjectile;
    struct TimelineEvent_Compat event;
    int ok;

    if (!build_world(&world)) return 1;
    projectile = (struct DungeonProjectile_Compat*)calloc(1, sizeof(*projectile));
    rawProjectile = (unsigned char*)calloc(8, 1);
    if (!projectile || !rawProjectile) {
        free(projectile);
        free(rawProjectile);
        F0883_WORLD_Free_Compat(&world);
        return 1;
    }
    projectile->next = THING_ENDOFLIST;
    projectile->slot = THING_NONE;
    projectile->kineticEnergy = 12;
    projectile->attack = 34;
    projectile->eventIndex = 0;
    rawProjectile[0] = 0xfe;
    rawProjectile[1] = 0xff;
    rawProjectile[2] = 0xff;
    rawProjectile[3] = 0xff;
    rawProjectile[4] = 12;
    rawProjectile[5] = 34;
    world.things->projectiles = projectile;
    world.things->projectileCount = 1;
    world.things->thingCounts[THING_TYPE_PROJECTILE] = 1;
    world.things->rawThingData[THING_TYPE_PROJECTILE] = rawProjectile;
    memset(&event, 0, sizeof(event));
    event.kind = TIMELINE_EVENT_PROJECTILE_MOVE;
    event.aux0 = 0;
    if (!F0721_TIMELINE_Schedule_Compat(&world.timeline, &event)) {
        F0883_WORLD_Free_Compat(&world);
        return 1;
    }
    ok = expect(F0890g_ORCH_ValidateF0218ImpactOwner_Compat(&world, 0) == 1,
                "F0218 admits the exact raw C14 C48/C49 owner") &&
         expect((world.timeline.events[0].aux0 = 1,
                 F0890g_ORCH_ValidateF0218ImpactOwner_Compat(&world, 0)) == 0,
                "F0218 rejects a C48/C49 event owned by another C14") &&
         expect((world.timeline.events[0].aux0 = 0,
                 rawProjectile[6] = 1,
                 F0890g_ORCH_ValidateF0218ImpactOwner_Compat(&world, 0)) == 0,
                "F0218 rejects raw C14 EventIndex drift before mutation");
    F0883_WORLD_Free_Compat(&world);
    return ok ? 0 : 1;
}

/* ReDMCSB PROJEXPL.C F0219:687-714 updates the decoded C14 record before
 * the next C49 is queued.  Without this bridge an original save exported
 * after a live flight step retained the projectile's launch energy/attack. */
static int test_m10_f0219_keeps_original_c14_motion_fields_live(void)
{
    struct GameWorld_Compat world;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    struct DungeonThings_Compat things;
    struct DungeonProjectile_Compat sourceProjectile;
    unsigned char rawProjectile[8];
    unsigned short squareFirstThings[3];
    unsigned char squareData[3];
    struct TimelineEvent_Compat event;
    unsigned short projectileThing;

    memset(&world, 0, sizeof(world));
    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(&map, 0, sizeof(map));
    memset(&tiles, 0, sizeof(tiles));
    memset(&things, 0, sizeof(things));
    memset(&sourceProjectile, 0, sizeof(sourceProjectile));
    memset(rawProjectile, 0, sizeof(rawProjectile));
    memset(squareFirstThings, 0xff, sizeof(squareFirstThings));
    memset(squareData, DUNGEON_ELEMENT_CORRIDOR << 5, sizeof(squareData));
    squareData[0] |= DUNGEON_SQUARE_MASK_THING_LIST;
    memset(&event, 0, sizeof(event));

    if (!F0881_WORLD_InitDefault_Compat(&world, 0xF0219u)) return 1;
    dungeon.loaded = 1;
    dungeon.tilesLoaded = 1;
    dungeon.header.mapCount = 1;
    dungeon.maps = &map;
    dungeon.tiles = &tiles;
    map.width = 3;
    map.height = 1;
    tiles.squareCount = 3;
    tiles.squareData = squareData;
    things.loaded = 1;
    things.projectiles = &sourceProjectile;
    things.projectileCount = 1;
    things.thingCounts[THING_TYPE_PROJECTILE] = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 3;
    projectileThing = (unsigned short)((THING_TYPE_PROJECTILE << 10) |
                                       (1u << 14));
    sourceProjectile.next = THING_ENDOFLIST;
    sourceProjectile.slot = THING_NONE;
    sourceProjectile.kineticEnergy = 20;
    sourceProjectile.attack = 30;
    sourceProjectile.eventIndex = 9;
    rawProjectile[0] = (unsigned char)(sourceProjectile.next & 0xffu);
    rawProjectile[1] = (unsigned char)(sourceProjectile.next >> 8);
    rawProjectile[2] = (unsigned char)(sourceProjectile.slot & 0xffu);
    rawProjectile[3] = (unsigned char)(sourceProjectile.slot >> 8);
    rawProjectile[4] = sourceProjectile.kineticEnergy;
    rawProjectile[5] = sourceProjectile.attack;
    rawProjectile[6] = (unsigned char)(sourceProjectile.eventIndex & 0xffu);
    rawProjectile[7] = (unsigned char)(sourceProjectile.eventIndex >> 8);
    things.rawThingData[THING_TYPE_PROJECTILE] = rawProjectile;
    squareFirstThings[0] = projectileThing;

    world.dungeon = &dungeon;
    world.things = &things;
    world.projectiles.count = 1;
    world.projectiles.entries[0].slotIndex = 0;
    world.projectiles.entries[0].reserved3 = 1;
    world.projectiles.entries[0].mapIndex = 0;
    world.projectiles.entries[0].mapX = 0;
    world.projectiles.entries[0].mapY = 0;
    world.projectiles.entries[0].cell = 1;
    world.projectiles.entries[0].direction = 1;
    world.projectiles.entries[0].kineticEnergy = 20;
    world.projectiles.entries[0].attack = 30;
    world.projectiles.entries[0].stepEnergy = 4;
    world.projectiles.entries[0].firstMoveGraceFlag = 0;
    world.projectiles.entries[0].reserved1 = THING_NONE;
    world.gameTick = 100;
    world.timeline.nowTick = 100;
    event.kind = TIMELINE_EVENT_PROJECTILE_MOVE;
    event.fireAtTick = 100;
    event.mapIndex = 0;
    event.mapX = 0;
    event.mapY = 0;
    event.cell = 1;
    event.aux0 = 0;
    if (!F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) ||
        F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) != ORCH_OK) {
        return 1;
    }
    return expect(world.projectiles.entries[0].mapX == 1,
                  "F0219 moves live projectile") &&
           expect(world.projectiles.entries[0].kineticEnergy == 16 &&
                  world.projectiles.entries[0].attack == 26,
                  "F0219 updates live kinetic fields") &&
           expect(sourceProjectile.kineticEnergy == 16 &&
                  sourceProjectile.attack == 26,
                  "F0219 updates decoded C14 kinetic fields") &&
           expect(rawProjectile[4] == 16 && rawProjectile[5] == 26,
                  "F0219 updates raw C14 kinetic bytes") &&
           expect(rawProjectile[6] == 0 && rawProjectile[7] == 0,
                  "F0219 updates raw C14 event index") &&
           expect(squareFirstThings[0] == THING_ENDOFLIST &&
                  THING_GET_TYPE(squareFirstThings[1]) == THING_TYPE_PROJECTILE &&
                  THING_GET_INDEX(squareFirstThings[1]) == 0,
                  "F0219 relinks original C14 thing") &&
           expect(world.timeline.count == 1 &&
                  world.timeline.events[0].kind == TIMELINE_EVENT_PROJECTILE_MOVE,
                  "F0219 queues next C48/C49 event") ? 0 : 1;
}

/* F0219 must not commit its flight state before it verifies each later C14
 * EventIndex affected by the C48/C49 insertion. */
static int test_f0219_rejects_drifted_shifted_c14_before_reschedule(void)
{
    struct GameWorld_Compat world;
    struct DungeonThings_Compat things;
    struct DungeonProjectile_Compat projectiles[2];
    unsigned char rawProjectiles[16] = {
        0xfe, 0xff, 0xff, 0xff, 20, 30, 0, 0,
        0xfe, 0xff, 0xff, 0xff, 19, 30, 0, 0
    };
    struct TimelineEvent_Compat event;

    memset(&world, 0, sizeof(world));
    memset(&things, 0, sizeof(things));
    memset(projectiles, 0, sizeof(projectiles));
    memset(&event, 0, sizeof(event));
    if (!F0881_WORLD_InitDefault_Compat(&world, 0xF0219u)) return 1;

    things.projectiles = projectiles;
    things.projectileCount = 2;
    things.thingCounts[THING_TYPE_PROJECTILE] = 2;
    things.rawThingData[THING_TYPE_PROJECTILE] = rawProjectiles;
    projectiles[0].next = THING_ENDOFLIST;
    projectiles[0].slot = THING_NONE;
    projectiles[0].kineticEnergy = 20;
    projectiles[0].attack = 30;
    projectiles[0].eventIndex = 0;
    projectiles[1].next = THING_ENDOFLIST;
    projectiles[1].slot = THING_NONE;
    projectiles[1].kineticEnergy = 20;
    projectiles[1].attack = 30;
    projectiles[1].eventIndex = 0;
    world.things = &things;
    event.kind = TIMELINE_EVENT_PROJECTILE_MOVE;
    event.fireAtTick = 100u;
    event.aux0 = 0;
    {
        int reject = F0890h_ORCH_AdmitF0219Reschedule_Compat(&world, 0, &event);
        int admit;
        rawProjectiles[12] = 20;
        admit = F0890h_ORCH_AdmitF0219Reschedule_Compat(&world, 0, &event);
        rawProjectiles[12] = 19;
        return expect(reject == 0,
                      "F0219 rejects a drifted C14 shifted by the next C48/C49") &&
               expect(projectiles[0].kineticEnergy == 20 && rawProjectiles[4] == 20 &&
                      projectiles[1].eventIndex == 0 && rawProjectiles[12] == 19,
                      "F0219 rejection leaves both C14 owners and raw bytes untouched") &&
               expect(admit == 1,
                      "F0219 admits the requeue once every shifted raw C14 agrees") ? 0 : 1;
    }
}

static int run_m10_f0221_fluxcage_fixture(int drift_raw_c15)
{
    struct GameWorld_Compat world;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    struct DungeonThings_Compat things;
    struct DungeonProjectile_Compat sourceProjectile;
    struct DungeonExplosion_Compat sourceExplosion;
    struct TimelineEvent_Compat event;
    unsigned char rawProjectile[8] = { 0xfe, 0xff, 0xff, 0xff, 20, 30, 0, 0 };
    unsigned char rawExplosion[4] = { 0xfe, 0xff, 50, 0 };
    unsigned char squareData[2] = {
        (unsigned char)((DUNGEON_ELEMENT_CORRIDOR << 5) | DUNGEON_SQUARE_MASK_THING_LIST),
        (unsigned char)((DUNGEON_ELEMENT_CORRIDOR << 5) | DUNGEON_SQUARE_MASK_THING_LIST)
    };
    unsigned short squareFirstThings[2] = {
        (unsigned short)((1u << 14) | (THING_TYPE_PROJECTILE << 10)),
        (unsigned short)(THING_TYPE_EXPLOSION << 10)
    };
    unsigned short columns[2] = { 0, 1 };

    memset(&world, 0, sizeof(world));
    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(&map, 0, sizeof(map));
    memset(&tiles, 0, sizeof(tiles));
    memset(&things, 0, sizeof(things));
    memset(&sourceProjectile, 0, sizeof(sourceProjectile));
    memset(&sourceExplosion, 0, sizeof(sourceExplosion));
    memset(&event, 0, sizeof(event));
    if (!F0881_WORLD_InitDefault_Compat(&world, 0xF0221u)) return 0;

    dungeon.loaded = 1;
    dungeon.tilesLoaded = 1;
    dungeon.header.mapCount = 1;
    dungeon.maps = &map;
    dungeon.tiles = &tiles;
    dungeon.columnsCumulativeSquareFirstThingCount = columns;
    dungeon.dungeonColumnCount = 2;
    map.width = 2;
    map.height = 1;
    tiles.squareData = squareData;
    tiles.squareCount = 2;
    sourceProjectile.next = THING_ENDOFLIST;
    sourceProjectile.slot = THING_NONE;
    sourceProjectile.kineticEnergy = 20;
    sourceProjectile.attack = 30;
    sourceProjectile.eventIndex = 0;
    sourceExplosion.next = THING_ENDOFLIST;
    sourceExplosion.type = 50;
    sourceExplosion.centered = 0;
    sourceExplosion.attack = 0;
    things.loaded = 1;
    things.projectiles = &sourceProjectile;
    things.projectileCount = 1;
    things.explosions = &sourceExplosion;
    things.explosionCount = 1;
    things.thingCounts[THING_TYPE_PROJECTILE] = 1;
    things.thingCounts[THING_TYPE_EXPLOSION] = 1;
    things.rawThingData[THING_TYPE_PROJECTILE] = rawProjectile;
    things.rawThingData[THING_TYPE_EXPLOSION] = rawExplosion;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 2;
    if (drift_raw_c15) rawExplosion[3] = 1;

    world.dungeon = &dungeon;
    world.things = &things;
    world.projectiles.count = 1;
    world.projectiles.entries[0].slotIndex = 0;
    world.projectiles.entries[0].reserved3 = 1;
    world.projectiles.entries[0].mapIndex = 0;
    world.projectiles.entries[0].mapX = 0;
    world.projectiles.entries[0].mapY = 0;
    world.projectiles.entries[0].cell = 1;
    world.projectiles.entries[0].direction = 1;
    world.projectiles.entries[0].kineticEnergy = 20;
    world.projectiles.entries[0].attack = 30;
    world.projectiles.entries[0].stepEnergy = 4;
    world.projectiles.entries[0].reserved1 = THING_NONE;
    world.gameTick = 100;
    world.timeline.nowTick = 100;
    event.kind = TIMELINE_EVENT_PROJECTILE_MOVE;
    event.fireAtTick = world.gameTick;
    event.mapIndex = 0;
    event.mapX = 0;
    event.mapY = 0;
    event.cell = 1;
    event.aux0 = 0;
    if (!F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) ||
        F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) != ORCH_OK) {
        return 0;
    }
    /* PROJEXPL.C F0219:720-739 admits the corridor and links the C14;
     * F0221 is a fusion query, not a projectile collision gate. C15 attack
     * bytes therefore do not determine passage, even when mirrors differ. */
    return world.projectiles.entries[0].reserved3 == 1 &&
           world.projectiles.entries[0].mapX == 1 &&
           sourceProjectile.kineticEnergy == 16 && rawProjectile[4] == 16 &&
           sourceProjectile.next == THING_ENDOFLIST &&
           rawProjectile[0] == 0xfe && rawProjectile[1] == 0xff &&
           rawExplosion[3] == (drift_raw_c15 ? 1 : 0);
}

static int test_m10_f0221_uses_authenticated_c15_fluxcage(void)
{
    return expect(run_m10_f0221_fluxcage_fixture(0),
                  "source C14 passes C15 fluxcage without retirement") &&
           expect(run_m10_f0221_fluxcage_fixture(1),
                  "F0219 passage does not depend on unrelated C15 attack bytes") ? 0 : 1;
}

static int test_m10_f0219_rejects_drifted_raw_c14_before_mutation(void)
{
    struct GameWorld_Compat world;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    struct DungeonThings_Compat things;
    struct DungeonProjectile_Compat sourceProjectile;
    unsigned char rawProjectile[8];
    struct TimelineEvent_Compat event;

    memset(&world, 0, sizeof(world));
    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    memset(&things, 0, sizeof(things));
    memset(&sourceProjectile, 0, sizeof(sourceProjectile));
    memset(rawProjectile, 0, sizeof(rawProjectile));
    memset(&event, 0, sizeof(event));
    if (!F0881_WORLD_InitDefault_Compat(&world, 0xC140u)) return 1;

    things.projectiles = &sourceProjectile;
    things.projectileCount = 1;
    things.thingCounts[THING_TYPE_PROJECTILE] = 1;
    sourceProjectile.next = THING_ENDOFLIST;
    sourceProjectile.slot = THING_NONE;
    sourceProjectile.kineticEnergy = 20;
    sourceProjectile.attack = 30;
    sourceProjectile.eventIndex = 0;
    rawProjectile[0] = 0xff;
    rawProjectile[1] = 0xff;
    rawProjectile[2] = 0xff;
    rawProjectile[3] = 0xff;
    rawProjectile[4] = 19; /* authenticated C14 disagrees with decoded KE */
    rawProjectile[5] = 30;
    things.rawThingData[THING_TYPE_PROJECTILE] = rawProjectile;
    world.things = &things;
    world.projectiles.count = 1;
    world.projectiles.entries[0].slotIndex = 0;
    world.projectiles.entries[0].reserved3 = 1;
    world.projectiles.entries[0].kineticEnergy = 20;
    world.projectiles.entries[0].attack = 30;
    world.projectiles.entries[0].stepEnergy = 4;
    event.kind = TIMELINE_EVENT_PROJECTILE_MOVE;
    event.fireAtTick = world.gameTick;
    event.aux0 = 0;
    if (!expect(F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) == 1,
                "F0219 schedule drifted C14") ||
        !expect(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK,
                "F0219 dispatch drifted C14") ||
        !expect(world.projectiles.entries[0].kineticEnergy == 20 &&
                sourceProjectile.kineticEnergy == 20 && rawProjectile[4] == 19,
                "F0219 rejects C14 drift before mutation")) {
        F0883_WORLD_Free_Compat(&world);
        return 1;
    }
    F0883_WORLD_Free_Compat(&world);
    return 0;
}

static int run_m10_f0217_thrown_potion_fixture(int mode)
{
    struct GameWorld_Compat world;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    struct DungeonThings_Compat things;
    struct DungeonProjectile_Compat sourceProjectile;
    struct DungeonPotion_Compat potion;
    struct DungeonExplosion_Compat sourceExplosions[2];
    unsigned short squareFirstThings[2];
    unsigned short columnSftBase[2] = { 0, 1 };
    unsigned char squareData[2];
    unsigned char rawProjectile[8];
    unsigned char rawPotion[4];
    unsigned char rawExplosion[8];
    struct TimelineEvent_Compat event;
    unsigned short projectileThing;
    unsigned short potionThing;
    int liveExplosionSlot;
    int i;

    memset(&world, 0, sizeof(world));
    memset(&input, 0, sizeof(input));
    memset(&result, 0, sizeof(result));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(&map, 0, sizeof(map));
    memset(&tiles, 0, sizeof(tiles));
    memset(&things, 0, sizeof(things));
    memset(&sourceProjectile, 0, sizeof(sourceProjectile));
    memset(&potion, 0, sizeof(potion));
    memset(sourceExplosions, 0, sizeof(sourceExplosions));
    memset(squareFirstThings, 0xff, sizeof(squareFirstThings));
    memset(rawProjectile, 0, sizeof(rawProjectile));
    memset(rawPotion, 0, sizeof(rawPotion));
    memset(rawExplosion, 0, sizeof(rawExplosion));
    memset(&event, 0, sizeof(event));
    if (!F0881_WORLD_InitDefault_Compat(&world, 0xF0215u)) return 1;

    dungeon.loaded = 1;
    dungeon.tilesLoaded = 1;
    dungeon.header.mapCount = 1;
    dungeon.maps = &map;
    dungeon.tiles = &tiles;
    dungeon.columnsCumulativeSquareFirstThingCount = columnSftBase;
    dungeon.dungeonColumnCount = 2;
    map.width = 2;
    map.height = 1;
    tiles.squareCount = 2;
    tiles.squareData = squareData;
    squareData[0] = (unsigned char)(DUNGEON_ELEMENT_CORRIDOR << 5) |
                    DUNGEON_SQUARE_MASK_THING_LIST;
    squareData[1] = (unsigned char)((DUNGEON_ELEMENT_WALL << 5) |
                                     DUNGEON_SQUARE_MASK_THING_LIST);
    projectileThing = (unsigned short)((THING_TYPE_PROJECTILE << 10) |
                                       (1u << 14));
    potionThing = (unsigned short)(THING_TYPE_POTION << 10);
    things.loaded = 1;
    things.projectiles = &sourceProjectile;
    things.projectileCount = 1;
    things.potions = &potion;
    things.potionCount = 1;
    things.explosions = sourceExplosions;
    things.explosionCount = 2;
    things.thingCounts[THING_TYPE_PROJECTILE] = 1;
    things.thingCounts[THING_TYPE_POTION] = 1;
    things.thingCounts[THING_TYPE_EXPLOSION] = 2;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 2;
    things.rawThingData[THING_TYPE_PROJECTILE] = rawProjectile;
    things.rawThingData[THING_TYPE_POTION] = rawPotion;
    things.rawThingData[THING_TYPE_EXPLOSION] = rawExplosion;
    sourceProjectile.next = THING_ENDOFLIST;
    sourceProjectile.slot = potionThing;
    sourceProjectile.kineticEnergy = 12;
    sourceProjectile.attack = 5;
    sourceProjectile.eventIndex = 0;
    potion.next = THING_ENDOFLIST;
    potion.power = 77;
    potion.type = 3;
    rawProjectile[0] = 0xfe; rawProjectile[1] = 0xff;
    rawProjectile[2] = (unsigned char)(potionThing & 0xffu);
    rawProjectile[3] = (unsigned char)(potionThing >> 8);
    rawProjectile[4] = 12; rawProjectile[5] = 5;
    rawPotion[0] = 0xfe; rawPotion[1] = 0xff;
    rawPotion[2] = 77; rawPotion[3] = 3;
    if (mode == 1) rawPotion[2] ^= 1u;
    sourceExplosions[0].next = THING_ENDOFLIST;
    sourceExplosions[0].type = C050_EXPLOSION_FLUXCAGE;
    sourceExplosions[1].next = THING_NONE;
    rawExplosion[0] = 0xfe; rawExplosion[1] = 0xff;
    rawExplosion[2] = C050_EXPLOSION_FLUXCAGE;
    rawExplosion[4] = 0xff; rawExplosion[5] = 0xff;
    squareFirstThings[0] = projectileThing;
    squareFirstThings[1] = (unsigned short)(THING_TYPE_EXPLOSION << 10);

    world.dungeon = &dungeon;
    world.things = &things;
    world.projectiles.count = 1;
    world.projectiles.entries[0].slotIndex = 0;
    world.projectiles.entries[0].reserved3 = 1;
    world.projectiles.entries[0].mapIndex = 0;
    world.projectiles.entries[0].mapX = 0;
    world.projectiles.entries[0].mapY = 0;
    world.projectiles.entries[0].cell = 1;
    world.projectiles.entries[0].direction = 1;
    world.projectiles.entries[0].kineticEnergy = 12;
    world.projectiles.entries[0].attack = 5;
    world.projectiles.entries[0].stepEnergy = 4;
    world.projectiles.entries[0].projectileSubtype = PROJECTILE_SUBTYPE_POISON_CLOUD;
    world.projectiles.entries[0].reserved1 = potionThing;
    world.projectiles.entries[0].associatedPotionPower = 77;
    world.projectiles.entries[0].flags = PROJECTILE_FLAG_REMOVE_POTION_ON_IMPACT;
    if (mode == 2) {
        world.explosions.count = EXPLOSION_LIST_CAPACITY;
        for (i = 0; i < EXPLOSION_LIST_CAPACITY; ++i) {
            world.explosions.entries[i].reserved0 = 1;
        }
    }
    event.kind = TIMELINE_EVENT_PROJECTILE_MOVE;
    event.fireAtTick = world.gameTick;
    event.aux0 = 0;
    if (!expect(F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) == 1,
                "F0215 schedules authenticated potion projectile") ||
        !expect(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK,
                "F0215 dispatches authenticated potion projectile") ||
        !expect(world.projectiles.count == 0 && sourceProjectile.next == THING_NONE &&
                potion.next == THING_NONE && rawProjectile[0] == 0xff &&
                rawProjectile[1] == 0xff && rawPotion[0] == 0xff &&
                rawPotion[1] == 0xff && rawPotion[2] == (unsigned char)(mode == 1 ? 76 : 77) &&
                rawPotion[3] == 3,
                "F0215 deletes C14 and consumes the matching raw C05 only") ||
        !expect((mode != 0 && mode != 3 && mode != 4) ||
                (world.explosions.count == 1 && sourceExplosions[1].next == THING_ENDOFLIST &&
                sourceExplosions[1].type == C007_EXPLOSION_POISON_CLOUD &&
                sourceExplosions[1].centered == 1 && sourceExplosions[1].attack == 77 &&
                rawExplosion[4] == 0xfe && rawExplosion[5] == 0xff &&
                rawExplosion[6] == (unsigned char)(C007_EXPLOSION_POISON_CLOUD | 0x80u) &&
                rawExplosion[7] == 77 &&
                squareFirstThings[1] == (unsigned short)(THING_TYPE_EXPLOSION << 10) &&
                squareFirstThings[0] ==
                    (unsigned short)(THING_TYPE_EXPLOSION << 10 | 1) &&
                sourceExplosions[0].next == THING_ENDOFLIST &&
                world.timeline.count == 1 &&
                world.timeline.events[0].mapX == 0 &&
                world.timeline.events[0].kind == TIMELINE_EVENT_EXPLOSION_ADVANCE &&
                world.timeline.events[0].aux3 == (int)dm1_v1_c15_layout_fingerprint_pc34(rawExplosion + 4, 4) &&
                world.timeline.events[0].cell == 0),
                "F0219:724 publishes wall-impact C15/C25 on source square") ||
        !expect(mode == 0 || mode == 3 || mode == 4 ||
                (sourceExplosions[1].next == THING_NONE &&
                 rawExplosion[4] == 0xff && rawExplosion[5] == 0xff &&
                 squareFirstThings[0] == (unsigned short)(THING_TYPE_EXPLOSION << 10) &&
                 squareFirstThings[1] == THING_NONE &&
                 sourceExplosions[0].next == THING_ENDOFLIST &&
                 world.timeline.count == 0 &&
                 (mode != 1 || world.explosions.count == 0) &&
                 (mode != 2 || world.explosions.count == EXPLOSION_LIST_CAPACITY)),
                "F0217 rejects drift/full runtime pool without retaining C15/C25")) {
        fprintf(stderr, "F0217 mode=%d explosions=%d next=%04x type=%u centered=%u attack=%u sft=%04x,%04x oldnext=%04x timeline=%u mapX=%d\n",
                mode, world.explosions.count, sourceExplosions[1].next,
                sourceExplosions[1].type, sourceExplosions[1].centered,
                sourceExplosions[1].attack, squareFirstThings[0], squareFirstThings[1],
                sourceExplosions[0].next, world.timeline.count,
                world.timeline.count ? world.timeline.events[0].mapX : -1);
        F0883_WORLD_Free_Compat(&world);
        return 1;
    }
    if (mode == 3) {
        /* F0220 must reject a C25 whose live explosion drifted after the
         * source C15/C25 publication.  The raw C15 remains authoritative. */
        liveExplosionSlot = world.timeline.events[0].aux0;
        world.explosions.entries[liveExplosionSlot].attack = 76;
        if (!expect(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK,
                    "F0220 dispatches a stale live C15/C25 candidate") ||
            !expect(world.explosions.entries[liveExplosionSlot].attack == 76 &&
                    sourceExplosions[1].attack == 77 && rawExplosion[7] == 77 &&
                    world.timeline.count == 0,
                    "F0220 rejects live C15/C25 drift before mutation")) {
            F0883_WORLD_Free_Compat(&world);
            return 1;
        }
    }
    if (mode == 4) {
        liveExplosionSlot = world.timeline.events[0].aux0;
        if (!expect(F0884_ORCH_AdvanceOneTick_Compat(&world, &input, &result) == ORCH_OK,
                    "F0826 advances an authenticated persistent C15") ||
            !expect(sourceExplosions[1].attack == 74 && rawExplosion[7] == 74 &&
                    world.explosions.entries[liveExplosionSlot].attack == 74 &&
                    world.timeline.count == 1 &&
                    world.timeline.events[0].kind == TIMELINE_EVENT_EXPLOSION_ADVANCE &&
                    world.timeline.events[0].aux3 != 0,
                    "F0826 carries the refreshed raw C15/C25 owner")) {
            F0883_WORLD_Free_Compat(&world);
            return 1;
        }
    }
    F0883_WORLD_Free_Compat(&world);
    return 0;
}

static int test_m10_f0215_consumes_authenticated_thrown_potion(void)
{
    return run_m10_f0217_thrown_potion_fixture(0);
}

static int test_m10_f0217_rejects_drifted_c05_before_c15_publication(void)
{
    return run_m10_f0217_thrown_potion_fixture(1);
}

static int test_m10_f0217_rolls_back_c15_when_runtime_pool_is_full(void)
{
    return run_m10_f0217_thrown_potion_fixture(2);
}

static int test_m10_f0220_rejects_drifted_live_c15_c25_owner(void)
{
    return run_m10_f0217_thrown_potion_fixture(3);
}

static int test_timed_aspect_and_freeze_gate(int slot, int frozen, int eventType)
{
    struct GameWorld_Compat world;
    unsigned char aiBefore[sizeof(world.creatureAI[0])];
    unsigned char groupBefore[sizeof(world.things->groups[0])];
    struct TimelineEvent_Compat event;
    struct TickResult_Compat result;
    int ok;
    int i;
    const unsigned char siblings[4] = {0x12, 0x44, 0x21, 0x63};
    uint32_t seedBefore;
    if (!build_world(&world)) return 1;
    world.pc34ActiveGroupSourceCount = 1;
    world.things->groups[0].count = 3;
    if (frozen == 2 || frozen == 3) {
        world.things->groups[0].creatureType = CREATURE_TYPE_LORD_CHAOS;
        world.creatureAI[0].creatureType = CREATURE_TYPE_LORD_CHAOS;
    }
    for (i = 0; i < 4; ++i) world.things->groups[0].health[i] = 100;
    authenticate_group_c04(world.things, &world.things->groups[0],
                           world.things->rawThingData[THING_TYPE_GROUP]);
    memcpy(world.creatureAI[0].aspect, siblings, sizeof(siblings));
    world.creatureAI[0].aspect[slot] = 0xff;
    {
        /* Selected-slot updates belong to existing attack behavior.
         * Nonattack modes exercise the source whole-group/distant paths. */
        world.things->groups[0].behavior = frozen >= 5
            ? DM1_BEHAVIOR_FLEE : DM1_BEHAVIOR_ATTACK;
        world.creatureAI[0].stateKind = frozen >= 5 ? AI_STATE_FLEE : AI_STATE_ATTACK;
        authenticate_group_c04(world.things, &world.things->groups[0],
                               world.things->rawThingData[THING_TYPE_GROUP]);
    }
    if (frozen == 7 || frozen == 8 || frozen == 9) {
        world.things->groups[0].behavior = DM1_BEHAVIOR_WANDER;
        world.things->groups[0].direction = 2;
        world.creatureAI[0].stateKind = AI_STATE_WANDER;
        world.creatureAI[0].groupDirection = 2;
        world.pc34ActiveGroupDirections[0] = frozen == 9 ? 0x02 : 0xaa;
        authenticate_group_c04(world.things, &world.things->groups[0],
                               world.things->rawThingData[THING_TYPE_GROUP]);
    }
    if (frozen == 6) {
        unsigned char* squares = calloc(21, 1);
        unsigned short* columns = calloc(7, sizeof(*columns));
        if (!squares || !columns) {
            free(squares); free(columns);
            F0883_WORLD_Free_Compat(&world);
            return 1;
        }
        for (i = 0; i < 21; ++i) squares[i] = DUNGEON_ELEMENT_CORRIDOR << 5;
        squares[4] |= DUNGEON_SQUARE_MASK_THING_LIST;
        for (i = 2; i < 7; ++i) columns[i] = 1;
        free(world.dungeon->tiles[0].squareData);
        free(world.dungeon->columnsCumulativeSquareFirstThingCount);
        world.dungeon->tiles[0].squareData = squares;
        world.dungeon->tiles[0].squareCount = 21;
        world.dungeon->columnsCumulativeSquareFirstThingCount = columns;
        world.dungeon->dungeonColumnCount = 7;
        world.dungeon->maps[0].width = 7;
        world.party.mapX = 5;
        world.party.mapY = 1;
    }
    world.freezeLifeTicks = (frozen > 0 && frozen < 4) ? 8 : 0;
    world.gameWon = frozen == 3;
    if (frozen == 9) F0730_COMBAT_RngInit_Compat(&world.masterRng, (uint32_t)slot + 1u);
    seedBefore = world.masterRng.seed;
    memcpy(aiBefore, &world.creatureAI[0], sizeof(aiBefore));
    memcpy(groupBefore, &world.things->groups[0], sizeof(groupBefore));
    memset(&event, 0, sizeof(event));
    event.kind = TIMELINE_EVENT_CREATURE_REACTION;
    event.fireAtTick = world.gameTick;
    event.mapX = event.mapY = 1;
    event.aux2 = eventType;
    event.aux1 = world.things->groups[0].creatureType;
    event.aux4 = 0x100;
    event.aux3 = 20; /* Keep behavior dispatch outside this single-tick check. */
    /* Nonzero source timing fields must survive the GROUP.C F0209
     * Freeze Life retry (1962-1968), not merely zero-initialized payloads. */
    if (frozen == 1) {
        event.aux3 = 7;
        event.aux4 |= 5;
    }
    memset(&result, 0, sizeof(result));
    if (frozen == 7 && eventType == 31) {
        struct TimelineEvent_Compat old = event;
        old.fireAtTick = world.gameTick + 10000;
        old.aux2 = 37;
        if (!F0721_TIMELINE_Schedule_Compat(&world.timeline, &old)) return 1;
        old.aux2 = 99; /* Not a group event: F0181 must retain it. */
        if (!F0721_TIMELINE_Schedule_Compat(&world.timeline, &old)) return 1;
    }
    if (frozen == 8) {
        struct TimelineEvent_Compat filler = event;
        filler.fireAtTick = world.gameTick + 10000;
        for (i = 0; i < TIMELINE_QUEUE_CAPACITY - 1; ++i)
            if (!F0721_TIMELINE_Schedule_Compat(&world.timeline, &filler)) {
                F0883_WORLD_Free_Compat(&world);
                return 1;
            }
    }
    ok = F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) &&
         F0887_ORCH_DispatchTimelineEvents_Compat(&world, &result);
    if (frozen == 8) {
        struct RngState_Compat expectedRng;
        int retryFound = 0;
        F0730_COMBAT_RngInit_Compat(&expectedRng, seedBefore);
        (void)F0732_COMBAT_RngRandom_Compat(&expectedRng, 65536);
        /* The private fanout has no publication on failure. Its popped C37
         * input is restored to the now-free timeline slot for a later retry. */
        for (i = 0; i < world.timeline.count; ++i) {
            if (world.timeline.events[i].aux2 == event.aux2 &&
                world.timeline.events[i].fireAtTick == world.gameTick + 1u &&
                world.timeline.events[i].aux0 == event.aux0) {
                retryFound = 1;
            }
        }
        ok &= expect(world.timeline.count == TIMELINE_QUEUE_CAPACITY,
                    "failed attack fanout restores the popped queue slot");
        ok &= expect(retryFound,
                    "failed attack fanout restores its exact source event");
        ok &= expect(world.masterRng.seed == expectedRng.seed,
                    "failed attack fanout keeps the pre-fanout RNG state");
        ok &= expect(memcmp(aiBefore, &world.creatureAI[0], sizeof(aiBefore)) == 0 &&
                    memcmp(groupBefore, &world.things->groups[0], sizeof(groupBefore)) == 0,
                    "failed attack fanout publishes no partial group state");
    } else if (frozen == 3) {
        ok &= expect(world.masterRng.seed == seedBefore &&
                     world.creatureAI[0].aspect[slot] == 0xff &&
                     world.timeline.count == 0,
                     "victory consumes Lord Chaos event without RNG, aspects or retry");
    } else if (frozen == 1) {
        ok &= expect(memcmp(aiBefore, &world.creatureAI[0], sizeof(aiBefore)) == 0 &&
                     memcmp(groupBefore, &world.things->groups[0], sizeof(groupBefore)) == 0,
                     "Freeze Life preserves complete active and dungeon group state");
        ok &= expect(world.masterRng.seed == seedBefore &&
                     world.creatureAI[0].aspect[slot] == 0xff,
                     "Freeze Life defers timed events before aspect and RNG changes");
        ok &= expect(world.timeline.count == 1 &&
                     world.timeline.events[0].fireAtTick == world.gameTick + 4u &&
                     world.timeline.events[0].aux2 == event.aux2 &&
                     world.timeline.events[0].aux3 == event.aux3 &&
                     world.timeline.events[0].aux4 == event.aux4,
                     "Freeze Life retains event type and source ticks on four-tick retry");
    } else if (frozen == 9) {
        struct RngState_Compat expected;
        unsigned directions = 0x02;
        unsigned delay[4], aspectDelay[4];
        int j;
        F0730_COMBAT_RngInit_Compat(&expected, seedBefore);
        (void)F0732_COMBAT_RngRandom_Compat(&expected, 65536); /* F0228 */
        /* GROUP.C:2114-2128, F0205: opposite-facing slots turn sideways.
         * I34 type zero F0179 draws four offsets, flip and cadence. */
        for (i = 3; i >= 0; --i) {
            delay[i] = 1;
            if (((directions >> (i * 2)) & 3) != 2 &&
                !(i && F0732_COMBAT_RngRandom_Compat(&expected, 2))) {
                unsigned dir = ((F0732_COMBAT_RngRandom_Compat(&expected, 65536) & 2) + 3) & 3;
                directions = (directions & ~(3u << (i * 2))) | (dir << (i * 2));
                delay[i] = F0732_COMBAT_RngRandom_Compat(&expected, 4) + 2;
            }
            for (j = 0; j < 5; ++j)
                (void)F0732_COMBAT_RngRandom_Compat(&expected, 65536);
            aspectDelay[i] = 5 + F0732_COMBAT_RngRandom_Compat(&expected, 2);
        }
        ok &= expect(world.timeline.count == 4 &&
                     world.pc34ActiveGroupDirections[0] == directions &&
                     world.masterRng.seed == expected.seed,
                     "C37 mixed directions retain source turn order and exact RNG");
        for (j = 0; j < world.timeline.count; ++j) {
            int index = world.timeline.events[j].aux2 - 38;
            ok &= expect(index >= 0 && index < 4, "turning C37 retains behavior event family");
            if (index >= 0 && index < 4)
                ok &= expect(world.timeline.events[j].fireAtTick == world.gameTick + delay[index] &&
                             world.timeline.events[j].aux3 == (int)(aspectDelay[index] - delay[index]),
                             "turning C37 retains per-slot turn and aspect deadlines");
        }
    } else if (frozen == 7) {
        unsigned mask = 0;
        struct RngState_Compat expectedRng;
        F0730_COMBAT_RngInit_Compat(&expectedRng, seedBefore);
        /* One F0228 draw, then each already-facing slot draws one bounded
         * attack delay and six F0179 values for original I34 GI=0x623D. */
        for (i = 0; i < (eventType == 37 ? 25 : 29); ++i)
            (void)F0732_COMBAT_RngRandom_Compat(&expectedRng, 65536);
        for (i = 0; i < world.timeline.count; ++i) {
            int type = world.timeline.events[i].aux2;
            int index = type >= 38 ? type - 38 : type - 33;
            if (index >= 0 && index < 4) mask |= 1u << index;
        }
        ok &= expect(world.timeline.count == (eventType == 31 ? 5 : 4) && mask == 15 &&
                     world.things->groups[0].behavior == DM1_BEHAVIOR_ATTACK &&
                     world.masterRng.seed == expectedRng.seed &&
                     world.party.champions[0].hp.current == 100,
                     "aspect attack entry schedules every slot without immediate damage");
        if (eventType == 31)
            ok &= expect(world.timeline.events[4].aux2 == 99,
                         "C31 replaces old group events but retains non-group event");
        if (eventType == 37)
            for (i = 0; i < world.timeline.count; ++i)
                ok &= expect(world.timeline.events[i].fireAtTick == world.gameTick + 1u &&
                             world.timeline.events[i].aux2 == 41 - i,
                             "C37 aligned attack entry schedules descending slots at next tick");
    } else if (frozen == 6) {
        struct RngState_Compat expectedRng;
        F0730_COMBAT_RngInit_Compat(&expectedRng, seedBefore);
        /* F0228 still chooses the secondary direction for this same-row
         * party; only the subsequent F0179 draws are suppressed. */
        (void)F0732_COMBAT_RngRandom_Compat(&expectedRng, 65536);
        ok &= expect(world.creatureAI[0].aspect[slot] == 0xff &&
                     world.masterRng.seed == expectedRng.seed,
                     "distant nonattack group skips F0179 and its RNG draws");
        /* I34 type zero AnimationTicks=0x0254: nonattack cadence five.
         * F0208 promotes the earlier aspect and retains 20-5 ticks. */
        ok &= expect(world.timeline.count == 1 &&
                     world.timeline.events[0].fireAtTick == world.gameTick + 5u &&
                     world.timeline.events[0].aux2 == eventType &&
                     world.timeline.events[0].aux3 == 15,
                     "distant cadence and deferred behavior deadline reach F0208");
    } else {
        if (frozen == 4)
            ok &= expect((world.creatureAI[0].aspect[slot] & 0x80) != 0,
                         "C33-C36 retains ongoing attack aspect for attacking groups");
        ok &= expect(world.creatureAI[0].aspect[slot] != 0xff,
                     "C33-C36 actually updates selected creature aspect");
        if (frozen == 2)
            ok &= expect(world.masterRng.seed != seedBefore,
                         "Lord Chaos remains immune to Freeze Life");
        if (frozen == 5) {
            if (!(world.timeline.count == 1 &&
                  world.timeline.events[0].aux2 == eventType &&
                  world.timeline.events[0].fireAtTick >= world.gameTick + 5u &&
                  world.timeline.events[0].fireAtTick <= world.gameTick + 6u &&
                  world.timeline.events[0].fireAtTick + world.timeline.events[0].aux3 == world.gameTick + 20u)) {
                fprintf(stderr, "F0179 frozen5 slot%d input%d tick%u count%d", slot, eventType, world.gameTick, world.timeline.count);
                for (i = 0; i < world.timeline.count && i < 4; ++i)
                    fprintf(stderr, " event%d[type%d when%u ticks%d map%d/%d/%d]", i,
                            world.timeline.events[i].aux2, world.timeline.events[i].fireAtTick,
                            world.timeline.events[i].aux3, world.timeline.events[i].mapIndex,
                            world.timeline.events[i].mapX, world.timeline.events[i].mapY);
                fputc('\n', stderr);
            }
            ok &= expect(world.timeline.count == 1 &&
                         world.timeline.events[0].aux2 == eventType &&
                         world.timeline.events[0].fireAtTick >= world.gameTick + 5u &&
                         world.timeline.events[0].fireAtTick <= world.gameTick + 6u &&
                         world.timeline.events[0].fireAtTick +
                             world.timeline.events[0].aux3 == world.gameTick + 20u,
                         "whole-group F0179 deadline preserves deferred behavior time");
        }
    }
    for (i = 0; i < 4; ++i) {
        if (i != slot)
            ok &= expect(frozen == 5 || frozen == 7 || frozen == 9
                             ? world.creatureAI[0].aspect[i] != siblings[i]
                             : world.creatureAI[0].aspect[i] == siblings[i],
                         "aspect update follows source selected versus whole-group scope");
    }
    F0883_WORLD_Free_Compat(&world);
    return ok ? 0 : 1;
}

static int test_half_pair_attack_turn(unsigned seed)
{
    struct GameWorld_Compat world;
    struct TimelineEvent_Compat event;
    struct TickResult_Compat result;
    unsigned directions;
    struct RngState_Compat expectedRng;
    unsigned expectedDirections = 0;
    int turned = 0;
    int i, j;
    int ok;
    if (!build_world(&world)) return 1;
    world.pc34ActiveGroupSourceCount = 1;
    /* Original I34 type five Attributes=0x0581: half-square creature. */
    world.things->groups[0].creatureType = 5;
    world.creatureAI[0].creatureType = 5;
    authenticate_group_c04(world.things, &world.things->groups[0],
                           world.things->rawThingData[THING_TYPE_GROUP]);
    F0730_COMBAT_RngInit_Compat(&world.masterRng, seed);
    F0730_COMBAT_RngInit_Compat(&expectedRng, seed);
    (void)F0732_COMBAT_RngRandom_Compat(&expectedRng, 65536); /* F0228 */
    for (i = 1; i >= 0; --i) {
        if (((expectedDirections >> (i * 2)) & 3) != 2 &&
            !(i && F0732_COMBAT_RngRandom_Compat(&expectedRng, 2))) {
            if (!turned) {
                unsigned direction = ((F0732_COMBAT_RngRandom_Compat(&expectedRng, 65536) & 2) + 3) & 3;
                expectedDirections = direction | (direction << 2);
                turned = 1;
            }
            /* F0205 may return early, but F0209 still draws turn delay. */
            (void)F0732_COMBAT_RngRandom_Compat(&expectedRng, 4);
        }
        (void)F0732_COMBAT_RngRandom_Compat(&expectedRng, 4); /* C31 delay */
        /* Original I34 type-five GI=0x539D: four offset draws, flip,
         * and cadence. No production F0179 call builds this expectation. */
        for (j = 0; j < 6; ++j)
            (void)F0732_COMBAT_RngRandom_Compat(&expectedRng, 65536);
    }
    memset(&event, 0, sizeof(event));
    memset(&result, 0, sizeof(result));
    event.kind = TIMELINE_EVENT_CREATURE_REACTION;
    event.fireAtTick = world.gameTick;
    event.mapX = event.mapY = 1;
    event.aux1 = 5;
    event.aux2 = 31;
    event.aux3 = 20;
    event.aux4 = 0x100;
    ok = F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) &&
         F0887_ORCH_DispatchTimelineEvents_Compat(&world, &result);
    directions = world.pc34ActiveGroupDirections[0] & 15;
    ok &= expect(world.timeline.count == 2 && (directions == 5 || directions == 15),
                 "half-square attack pair takes only one sideways turn in this tick");
    ok &= expect(directions == expectedDirections && world.masterRng.seed == expectedRng.seed,
                 "suppressed pair turn retains the exact source delay and aspect RNG stream");
    F0883_WORLD_Free_Compat(&world);
    return ok ? 0 : 1;
}

/* GROUP.C F0205's G0395/G0396 state is not a per-F0209 local. A second
 * C38 dispatch for the same ACTIVE_GROUP storage row during the same game
 * time must take F0205's early return, even if an intervening host adapter
 * reloads the active direction receipt. */
static int test_half_pair_cross_dispatch_owner(void)
{
    struct GameWorld_Compat world;
    struct TimelineEvent_Compat event;
    struct TickResult_Compat result;
    int ok = 1;
    if (!build_world(&world)) return 1;
    world.gameTick = world.timeline.nowTick = 100;
    world.things->groups[0].creatureType = 5; /* I34 half-square type. */
    world.creatureAI[0].creatureType = 5;
    world.things->groups[0].behavior = DM1_BEHAVIOR_ATTACK;
    world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    world.pc34ActiveGroupSourceCount = 1;
    world.pc34ActiveGroupDirections[0] = 0; /* north, party is south */
    world.pc34ActiveGroupSourceSlot[0] = 7;
    world.pc34ActiveGroupSourceSlotValid[0] = 1;
    authenticate_group_c04(world.things, &world.things->groups[0],
                           world.things->rawThingData[THING_TYPE_GROUP]);
    F0730_COMBAT_RngInit_Compat(&world.masterRng, 1u);
    memset(&event, 0, sizeof(event));
    event.kind = TIMELINE_EVENT_CREATURE_REACTION;
    event.fireAtTick = world.gameTick;
    event.mapIndex = 0;
    event.mapX = 1;
    event.mapY = 1;
    event.aux0 = 0;
    event.aux1 = 5;
    event.aux2 = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0;
    event.aux3 = 20;
    event.aux4 = 0x100;
    ok &= expect(F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) == 1,
                 "schedule first same-tick half-pair C38 turn");
    memset(&result, 0, sizeof(result));
    ok &= expect(F0887_ORCH_DispatchTimelineEvents_Compat(&world, &result) == 1,
                 "dispatch first same-tick half-pair C38 turn");
    ok &= expect(world.pc34F0205LastHalfPairOwnerValid &&
                 world.pc34F0205LastHalfPairOwnerSlot == 7 &&
                 world.pc34F0205LastHalfPairOwnerTick == 100,
                 "first F0205 records stable source slot rather than row index");

    /* Re-read a stale source direction as a distinct F0209 invocation. */
    world.pc34ActiveGroupDirections[0] = 0;
    world.things->groups[0].direction = 0;
    authenticate_group_c04(world.things, &world.things->groups[0],
                           world.things->rawThingData[THING_TYPE_GROUP]);
    memset(&world.timeline, 0, sizeof(world.timeline));
    world.timeline.nowTick = world.gameTick;
    ok &= expect(F0721_TIMELINE_Schedule_Compat(&world.timeline, &event) == 1,
                 "schedule second same-tick half-pair C38 turn");
    memset(&result, 0, sizeof(result));
    ok &= expect(F0887_ORCH_DispatchTimelineEvents_Compat(&world, &result) == 1,
                 "dispatch second same-tick half-pair C38 turn");
    ok &= expect(world.pc34ActiveGroupDirections[0] == 0,
                 "same source slot suppresses F0205 direction mutation across dispatches");
    F0883_WORLD_Free_Compat(&world);
    return ok ? 0 : 1;
}

int main(void)
{
    int slot;
    int eventType;
    for (slot = 1; slot <= 128; ++slot)
        if (test_half_pair_attack_turn((unsigned)slot) != 0) return 1;
    if (test_half_pair_cross_dispatch_owner() != 0) return 1;
    for (slot = 0; slot < 4; ++slot)
        if (test_timed_aspect_and_freeze_gate(slot, 9, 37) != 0) return 1;
    if (test_timed_aspect_and_freeze_gate(0, 7, 31) != 0 ||
        test_timed_aspect_and_freeze_gate(0, 7, 32) != 0 ||
        test_timed_aspect_and_freeze_gate(0, 7, 37) != 0 ||
        test_timed_aspect_and_freeze_gate(0, 8, 37) != 0) return 1;
    for (slot = 0; slot < 4; ++slot)
        if (test_timed_aspect_and_freeze_gate(slot, 0, 33 + slot) != 0 ||
            test_timed_aspect_and_freeze_gate(slot, 1, 33 + slot) != 0 ||
            test_timed_aspect_and_freeze_gate(slot, 2, 33 + slot) != 0 ||
            test_timed_aspect_and_freeze_gate(slot, 3, 33 + slot) != 0 ||
            test_timed_aspect_and_freeze_gate(slot, 4, 33 + slot) != 0 ||
            test_timed_aspect_and_freeze_gate(slot, 5, 33 + slot) != 0 ||
            test_timed_aspect_and_freeze_gate(slot, 6, 33 + slot) != 0 ||
            test_timed_aspect_and_freeze_gate(slot, 7, 33 + slot) != 0 ||
            test_timed_aspect_and_freeze_gate(slot, 8, 33 + slot) != 0) return 1;
    for (eventType = 32; eventType <= 41; ++eventType) {
        if (eventType >= 33 && eventType <= 36) continue;
        if (test_timed_aspect_and_freeze_gate(0, 1, eventType) != 0) return 1;
    }
    if (!test_f0266_retires_raw_c14_before_same_slot_reuse()) return 1;
    if (test_f0206_rng_direction_adapter() != 0) return 1;
    if (test_f0231_c31_reaction_requires_raw_c04_sft_owner() != 0) return 1;
    if (test_m10_c38_preserves_packed_active_group_directions() != 0) return 1;
    if (test_m10_c29_reaction_moves_group_through_f0267(0) != 0) return 1;
    if (test_m10_c29_reaction_moves_group_through_f0267(1) != 0) return 1;
    if (test_m10_c29_reaction_moves_group_through_f0267(2) != 0) return 1;
    if (test_m10_c29_reaction_moves_group_through_f0267(3) != 0) return 1;
    if (test_m10_off_party_map_c29_is_consumed_without_group_mutation() != 0) return 1;
    if (test_m10_c38_turns_before_attack() != 0) return 1;
    if (test_m10_c39_to_c41_turn_their_own_packed_slots() != 0) return 1;
    /* F0190 owns C14/C25 compaction in its dedicated source-corpus suite.
     * Keep this F0205/F0209 target focused on reaction identity, turns and
     * F0267 physical movement. */
    (void)&test_m10_c38_checks_pending_projectile_before_cell_write;
    if (test_f0218_rejects_drifted_raw_c14_event_owner() != 0) return 1;
    if (test_m10_f0219_keeps_original_c14_motion_fields_live() != 0) return 1;
    if (test_f0219_rejects_drifted_shifted_c14_before_reschedule() != 0) return 1;
    if (test_m10_f0221_uses_authenticated_c15_fluxcage() != 0) return 1;
    if (test_m10_f0219_rejects_drifted_raw_c14_before_mutation() != 0) return 1;
    if (test_m10_f0215_consumes_authenticated_thrown_potion() != 0) return 1;
    if (test_m10_f0217_rejects_drifted_c05_before_c15_publication() != 0) return 1;
    if (test_m10_f0217_rolls_back_c15_when_runtime_pool_is_full() != 0) return 1;
    if (test_m10_f0220_rejects_drifted_live_c15_c25_owner() != 0) return 1;
    puts("PASS: DM1 F0205/F0206 packed active-group directions");
    return 0;
}
