#include "dm1_v1_melee_target_admission_pc34_compat.h"

#include <stdio.h>
#include <string.h>

static int check(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        return 0;
    }
    return 1;
}

/* Each call declares an independent cold admission scene; this is not a
 * World mutation, ACTIVE repair or live direction rewrite. The API's native
 * caller separately authenticates the actual floor/ACTIVE slot owner. */
static int native_cached_direction_case(int rawDirection, int activeCells,
                                       int activeThing, int sourceSlot,
                                       int expectValid)
{
    struct DungeonThings_Compat things;
    struct DungeonGroup_Compat group;
    struct DM1ActiveGroup_Compat active;
    struct TimelineEvent_Compat event;
    struct RngState_Compat rng;
    DM1_MeleeTargetAdmissionInputPc34 input;
    DM1_MeleeTargetAdmissionReceiptPc34 receipt;
    unsigned char raw[16] = {
        0xfe, 0xff, 0xfe, 0xff, 12, 0, 100, 0,
        100, 0, 0, 0, 0, 0, 0x20, 1
    };
    memset(&things, 0, sizeof(things));
    memset(&group, 0, sizeof(group));
    memset(&active, 0, sizeof(active));
    memset(&event, 0, sizeof(event));
    memset(&input, 0, sizeof(input));
    memset(&rng, 0, sizeof(rng));
    raw[15] = (unsigned char)rawDirection;
    things.loaded = 1;
    things.groups = &group;
    things.groupCount = things.thingCounts[THING_TYPE_GROUP] = 1;
    things.rawThingData[THING_TYPE_GROUP] = raw;
    group.next = group.slot = THING_ENDOFLIST;
    group.creatureType = 12;
    group.cells = 4;
    group.count = 1;
    group.health[0] = group.health[1] = 100;
    group.direction = 1; /* Valid independent cached off-map EAST. */
    active.groupThingIndex = activeThing;
    active.cells = activeCells;
    active.directions = 0x0a; /* Two current ACTIVE creatures face SOUTH. */
    event.kind = TIMELINE_EVENT_CREATURE_REACTION;
    event.fireAtTick = 55;
    event.mapX = event.mapY = 1;
    event.aux1 = 12;
    event.aux2 = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0;
    rng.seed = 0x13579bdfu;
    input.things = &things;
    input.group = &group;
    input.activeGroup = &active;
    input.event = &event;
    input.partyMapX = 2;
    input.partyMapY = 1;
    input.rng = &rng;
    int result = dm1_v1_melee_target_admit_native_f0229_f0230_pc34(
        &input, sourceSlot, &receipt);
    return check(result && receipt.valid == expectValid &&
                 rng.seed == 0x13579bdfu && raw[15] == rawDirection &&
                 group.direction == 1 && active.directions == 0x0a &&
                 (!expectValid || (receipt.targetMapX == 2 &&
                                  receipt.targetMapY == 1 &&
                                  receipt.rawC04FNV1a != 0)),
                 "native cached-direction scene preserves independent owners and live RNG");
}

int main(void)
{
    struct DungeonThings_Compat things;
    struct DungeonGroup_Compat group;
    struct DM1ActiveGroup_Compat active;
    struct TimelineEvent_Compat event;
    struct RngState_Compat rng;
    struct RngState_Compat rngBefore;
    DM1_MeleeTargetAdmissionInputPc34 input;
    DM1_MeleeTargetAdmissionReceiptPc34 receipt;
    unsigned char rawC04[16] = {
        0xfe, 0xff, 0xff, 0xff, 2, 0x04, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 1
    };
    int ok = 1;

    memset(&things, 0, sizeof(things));
    memset(&group, 0, sizeof(group));
    memset(&active, 0, sizeof(active));
    memset(&event, 0, sizeof(event));
    memset(&rng, 0, sizeof(rng));
    things.loaded = 1;
    things.groups = &group;
    things.groupCount = 1;
    things.thingCounts[THING_TYPE_GROUP] = 1;
    things.rawThingData[THING_TYPE_GROUP] = rawC04;
    group.next = THING_ENDOFLIST;
    group.slot = THING_NONE;
    group.creatureType = 2;
    group.cells = 0x04;
    group.count = 1;
    group.direction = 1;
    active.groupThingIndex = 0;
    active.cells = 0x04;
    active.directions = 1;
    event.kind = TIMELINE_EVENT_CREATURE_REACTION;
    event.fireAtTick = 55u;
    event.mapIndex = 0;
    event.mapX = 1;
    event.mapY = 1;
    event.aux0 = 0;
    event.aux1 = 2;
    event.aux2 = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0;
    rng.seed = 0x13579bdfu;
    rngBefore = rng;
    memset(&input, 0, sizeof(input));
    input.things = &things;
    input.groupIndex = 0;
    input.group = &group;
    input.activeGroup = &active;
    input.event = &event;
    input.partyMapIndex = 0;
    input.partyMapX = 2;
    input.partyMapY = 1;
    input.creatureIndex = 0;
    input.rng = &rng;

    ok &= check(dm1_v1_melee_target_admit_f0229_f0230_pc34(
                    &input, &receipt) && receipt.valid &&
                    receipt.targetMapIndex == 0 && receipt.targetMapX == 2 &&
                    receipt.targetMapY == 1 && receipt.rawC04FNV1a != 0u &&
                    receipt.c29C41FNV1a != 0u && receipt.orderedCells[0] >= 0 &&
                    receipt.orderedCells[0] <= 3,
                "F0229/F0230 admits matching C04 C38 and party coordinates");
    ok &= check(memcmp(&rng, &rngBefore, sizeof(rng)) == 0,
                "F0229 preview does not consume F0230 live RNG");
    rawC04[5] = 0x05;
    ok &= check(dm1_v1_melee_target_admit_f0229_f0230_pc34(
                    &input, &receipt) && !receipt.valid,
                "C04 cell drift blocks melee target admission");
    rawC04[5] = 0x04;
    active.directions = 2;
    ok &= check(dm1_v1_melee_target_admit_f0229_f0230_pc34(
                    &input, &receipt) && !receipt.valid,
                "compact cached-direction equality remains unchanged");
    active.directions = 1;
    input.partyMapIndex = 1;
    ok &= check(dm1_v1_melee_target_admit_f0229_f0230_pc34(
                    &input, &receipt) && !receipt.valid,
                "cross-map party target cannot reach F0230 preparation");

    ok &= native_cached_direction_case(1, 4, 0, 0, 1);
    ok &= native_cached_direction_case(0, 4, 0, 0, 0); /* Bad cached raw mirror. */
    ok &= native_cached_direction_case(1, 5, 0, 0, 0); /* Invalid ACTIVE cells. */
    ok &= native_cached_direction_case(1, 4, 1, 0, 0); /* Wrong ACTIVE identity. */
    ok &= native_cached_direction_case(1, 4, 0, 1, 0); /* Wrong raw ACTIVE slot. */
    if (!ok) return 1;
    puts("PASS: DM1 F0229/F0230 PC34 melee target admission");
    return 0;
}
