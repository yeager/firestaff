/* GROUP.C F0200:1398 / DEFS.H:4 / BASE.C F0028:1710-1718 I34.
 * Synthetic source owners, actual F0195/C37/F0209; no ordinary boot claim. */
#define FIRESTAFF_NATIVE_ATTACK_FANOUT_FIXTURE_ONLY
#include "test_dm1_native_group_attack_fanout_pc34_compat.c"
#undef FIRESTAFF_NATIVE_ATTACK_FANOUT_FIXTURE_ONLY

/* Independent literal source F0027/F0028 oracle. F0028 consumes the same
 * stream word, takes its shifted bit0, and is not modulo-one. */
static unsigned reference_word(uint32_t *seed)
{
    *seed = *seed * UINT32_C(0xbb40e62d) + UINT32_C(11);
    return (*seed >> 8) & 65535u;
}
static int reference_adjacent(uint32_t *seed, int *bit, int *gate)
{
    int sight = -10;
    sight += (int)(reference_word(seed) % 5u); /* Trolin XXX4 */
    sight += (int)(reference_word(seed) % 4u); /* Trolin smell3 */
    *gate = (int)(reference_word(seed) & 7u);
    *bit = -1;
    if (!*gate) {
        *bit = (int)(reference_word(seed) & 1u);
        sight += *bit + 5;
    }
    return 1 <= sight + (int)(reference_word(seed) & 7u) - 3;
}
static int choose_seed(int wantedBit, int skipDirection, int visible,
                       int oldVisible, uint32_t *selected)
{
    for (uint32_t seed = 0; seed < 100000u; ++seed) {
        uint32_t trial = seed;
        int bit, gate;
        if (skipDirection) (void)reference_word(&trial); /* real F0228 */
        int found = reference_adjacent(&trial, &bit, &gate);
        /* Modulo-one used the same draw but contributed no bit. */
        uint32_t oldTrial = seed;
        if (skipDirection) (void)reference_word(&oldTrial);
        int sight = -10 + (int)(reference_word(&oldTrial) % 5u);
        sight += (int)(reference_word(&oldTrial) % 4u);
        unsigned oldGate = reference_word(&oldTrial) & 7u;
        if (!oldGate) { (void)reference_word(&oldTrial); sight += 5; }
        int prior = 1 <= sight + (int)(reference_word(&oldTrial) & 7u) - 3;
        if (!gate && bit == wantedBit && found == visible && prior == oldVisible) {
            *selected = seed;
            return 1;
        }
    }
    return 0;
}
static int loaded_square_blocked(int x, int y, void *unused)
{
    (void)unused;
    if (x < 0 || x >= 3 || y < 0 || y >= 3) return 1;
    return (f.squares[0][x * 3 + y] >> 5) == DUNGEON_ELEMENT_WALL;
}
static int direct_source_visibility(int wantedBit)
{
    ProjectileOwnerSnapshot projectile;
    struct DM1GroupBehaviorContext_Compat ctx = {0};
    struct DM1ActiveGroup_Compat active = {0};
    struct RngState_Compat rng;
    uint32_t seed, expected;
    int bit, gate, distance = -1;
    RT_CHECK(prepare_visible_two_creature_bootstrap(&projectile));
    RT_CHECK(choose_seed(wantedBit, 0, wantedBit, 0, &seed));
    expected = seed;
    RT_CHECK(reference_adjacent(&expected, &bit, &gate) == wantedBit &&
             bit == wantedBit && !gate);
    RT_CHECK(F0890d_ORCH_GetCreatureInfoForWorld_Compat(
        &f.world, CREATURE_TYPE_TROLIN, &ctx.creatureInfo));
    RT_CHECK(DM1_XXX_RANGE(ctx.creatureInfo.ranges) == 4 &&
             DM1_SMELL_RANGE(ctx.creatureInfo.ranges) == 3 &&
             !(ctx.creatureInfo.attributes & DM1_ATTR_SEE_INVISIBLE));
    ctx.currentGroupMapX = ctx.currentGroupMapY = 1;
    ctx.partyMapX = 1; ctx.partyMapY = 0;
    ctx.currentGroupDistanceToParty = 1;
    ctx.creatureCount = 1;
    ctx.partyInvisibilityEventCount = 1;
    ctx.isViewSquareBlocked = loaded_square_blocked;
    active.directions = 0;
    rng = f.world.masterRng; rng.seed = seed;
    RT_CHECK(F0818a_DM1_GROUP_GetDistanceToVisiblePartyWithRoute_Compat(
        &ctx, &active, -1, &rng, &distance) == wantedBit &&
        distance == wantedBit && rng.seed == expected);
    /* The separately implemented core F0200 route uses actual loaded
     * dungeon squares, not the component's route callback. */
    f.world.magic.event71CountInvisibility = 1;
    f.world.lifecycle.status.invisibilityCount = 1;
    f.world.masterRng.seed = seed;
    RT_CHECK(F0890c_ORCH_GetGroupVisibleDistance_Compat(
        &f.world, &ctx, &f.groups[0]) == wantedBit &&
        f.world.masterRng.seed == expected && projectile_unchanged(&projectile));
    return 1;
}
static int actual_c37_visibility_bit(int wantedBit)
{
    ProjectileOwnerSnapshot projectile;
    struct DM1GroupAddEventPlan_Compat plans[2];
    struct DM1ActiveGroup_Compat active;
    struct DM1CreatureInfo_Compat info;
    struct RngState_Compat expectedRng;
    struct DM1_EventQueue_V1 expectedPool;
    struct DM1_Event_V1 popped, source, expected;
    struct TimelineEvent_Compat payload;
    struct TickResult_Compat result = {0};
    DM1RuntimeContext_Compat context = {0};
    int physicals[2], bit, gate;
    uint32_t seed, visibilitySeed;
    RT_CHECK(prepare_visible_two_creature_bootstrap(&projectile));
    /* Bit1 is decisive: previous modulo-one misses this adjacent party.
     * Bit0 control reaches the same genuine fanout without a false +1. */
    RT_CHECK(choose_seed(wantedBit, 1, 1, wantedBit ? 0 : 1, &seed));
    visibilitySeed = seed; (void)reference_word(&visibilitySeed);
    RT_CHECK(reference_adjacent(&visibilitySeed, &bit, &gate) == 1 &&
             bit == wantedBit && !gate);
    f.world.masterRng.seed = seed;
    f.world.magic.event71CountInvisibility = 1;
    f.world.lifecycle.status.invisibilityCount = 1;
    RT_CHECK(plan_source_attack_fanout(plans, &active, &expectedRng, &info));
    expectedPool = f.world.timeline.nativePool;
    RT_CHECK(dm1v1_event_extract_first(&expectedPool, &popped) && popped.type == 37);
    for (int creature = 1; creature >= 0; --creature) {
        memset(&expected, 0, sizeof(expected));
        expected.map_time = DM1_MAP_TIME_MAKE(0, plans[creature].mapTime);
        expected.type = (unsigned char)plans[creature].eventType;
        expected.priority = (unsigned char)(255 - info.movementTicks);
        expected.b_mapX = expected.b_mapY = 1;
        expected.c_cell = (unsigned char)plans[creature].ticks;
        expected.c_effect = (unsigned char)(plans[creature].ticks >> 8);
        physicals[creature] = dm1v1_event_add(&expectedPool, &expected);
    }
    context.projectileSourceProfileBound = 1;
    context.projectileSourceProfile = DM1_F0216_SOURCE_PC34;
    RT_CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(
        &f.world, &result, &context) == 1 && !f.world.pc34NativeTimelineFault &&
        f.groups[0].behavior == DM1_BEHAVIOR_ATTACK &&
        f.world.creatureAI[0].stateKind == AI_STATE_ATTACK &&
        !memcmp(&expectedRng, &f.world.masterRng, sizeof(expectedRng)) &&
        projectile_unchanged(&projectile));
    for (int creature = 1; creature >= 0; --creature) {
        RT_CHECK(physicals[creature] >= 0 && F0731_TIMELINE_NativeSlotLookup_Compat(
            &f.world.timeline, physicals[creature], &source, &payload) &&
            source_event_equal(&source, &expectedPool.events[physicals[creature]]) &&
            payload.aux2 == plans[creature].eventType);
    }
    RT_CHECK(f.world.timeline.nativePool.eventCount == expectedPool.eventCount &&
        f.world.timeline.nativePool.firstUnusedIndex == expectedPool.firstUnusedIndex &&
        !memcmp(f.world.timeline.nativePool.pc34FreeNext, expectedPool.pc34FreeNext,
                sizeof(expectedPool.pc34FreeNext)) &&
        !memcmp(f.world.timeline.nativePool.timeline, expectedPool.timeline,
                (size_t)expectedPool.eventCount * sizeof(expectedPool.timeline[0])));
    return 1;
}
int main(void)
{
    if (!run_actual_native_attack_fanout() ||
        !direct_source_visibility(0) || !direct_source_visibility(1) ||
        !actual_c37_visibility_bit(0) || !actual_c37_visibility_bit(1)) return 1;
    puts("PASS PC34 F0028 adjacent visibility bit and actual native C37 fanout");
    return 0;
}
