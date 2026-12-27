/* Native source C12: constructed F0321-shaped pending damage is consumed by
 * actual F0889/F0320. No test schedules a substitute C12 for that producer. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_pc34_c12_native_timeline.h"
#include "dm1_v1_sound_pc34_compat.h"
#include "memory_savegame_pc34_native_export_pc34_compat.h"
static ResidentTpFixture f;
static struct TickResult_Compat result;
static int clock_to(unsigned tick)
{
    RT_CHECK(tick >= f.world.timeline.nowTick &&
             F0724_TIMELINE_Tick_Compat(&f.world.timeline, tick - f.world.timeline.nowTick));
    f.world.gameTick = tick; return 1;
}
static int damage_fixture(int capacity)
{
    RT_CHECK(rt_init(&f, 0));
    /* The resident movement fixture creates a present champion directly;
     * F0881 deliberately leaves the leader at -1 until recruitment. Select
     * hero0 explicitly before testing the legacy active-champion adapter. */
    f.world.party.activeChampionIndex = 0;
    RT_CHECK(f.world.party.championCount >= 1 && f.world.party.champions[0].present);
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline, 100, capacity));
    memset(&result, 0, sizeof(result));
    return 1;
}
static void apply_damage(int hero, int damage, int legacy)
{
    if (legacy) {
        f.world.party.activeChampionIndex = hero;
        f.world.pendingCombat.damageApplied = damage;
        f.world.pendingCombat.woundMaskAdded = COMBAT_WOUND_TORSO;
    } else {
        f.world.pendingChampionCombat[hero].damageApplied = damage;
        f.world.pendingChampionCombat[hero].woundMaskAdded = COMBAT_WOUND_TORSO;
    }
    memset(&result, 0, sizeof(result));
    F0889_ORCH_ApplyPendingDamage_Compat(&f.world, &result);
}
static int hidden_emissions(int hero)
{
    int count = 0;
    for (int i = 0; i < result.emissionCount; ++i)
        if (result.emissions[i].kind == EMIT_CHAMPION_DAMAGE_HIDDEN &&
            result.emissions[i].payload[0] == hero) ++count;
    return count;
}
static int dispatch_damage(void)
{
    DM1RuntimeContext_Compat context;
    memset(&context, 0, sizeof(context));
    context.projectileSourceProfileBound = 1;
    context.projectileSourceProfile = DM1_F0216_SOURCE_PC34;
    memset(&result, 0, sizeof(result));
    return F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world, &result, &context);
}
static int test_actual_sparse_update_and_dispatch(void)
{
    struct DM1_Event_V1 raw, after;
    struct TimelineEvent_Compat host;
    struct DM1_EventQueue_V1 poolBefore;
    int physical;
    RT_CHECK(damage_fixture(8));
    for (int i = 0; i < 3; ++i)
        RT_CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&f.world, 0));
    apply_damage(0, 7, 0);
    RT_CHECK(f.world.party.champions[0].hp.current == 93 && result.emissionCount == 1 &&
             result.emissions[0].kind == EMIT_CHAMPION_DAMAGED &&
             f.world.pc34ChampionDamageEvents[0].active);
    physical = f.world.pc34ChampionDamageEvents[0].physicalSlot;
    RT_CHECK(physical == 3 && F0731_TIMELINE_NativeSlotLookup_Compat(
        &f.world.timeline, physical, &raw, &host));
    RT_CHECK(raw.type == DM1_EVENT_HIDE_DAMAGE_RECEIVED && raw.priority == 0 &&
             raw.map_time == DM1_MAP_TIME_MAKE(0, 105) && host.aux0 == 12 && host.aux2 == 12);
    for (int i = 0; i < 3; ++i)
        RT_CHECK(F0734_TIMELINE_NativeRemove_Compat(&f.world.timeline, i, NULL, NULL));
    RT_CHECK(physical > f.world.timeline.count && DM1_PC34_C12_Validate(&f.world));
    /* Construct an imported-opaque template, not original-import coverage.
     * B/C are genuinely unowned: only the queued EVENT is changed. */
    raw.b_mapX = 0xa5; raw.b_mapY = 0x7e; raw.c_cell = 0xd3; raw.c_effect = 0xf1;
    RT_CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(&f.world.timeline, physical, &raw, &host, 0));
    RT_CHECK(DM1_PC34_C12_Validate(&f.world) && clock_to(102));
    poolBefore = f.world.timeline.nativePool;
    apply_damage(0, 5, 1);
    RT_CHECK(!f.world.pc34NativeTimelineFault && f.world.party.champions[0].hp.current == 88 &&
             f.world.pc34ChampionDamageEvents[0].physicalSlot == physical &&
             f.world.timeline.count == 1 && F0731_TIMELINE_NativeSlotLookup_Compat(
                &f.world.timeline, physical, &after, &host));
    RT_CHECK(after.map_time == DM1_MAP_TIME_MAKE(0, 107) && after.type == raw.type &&
             after.priority == raw.priority && after.b_mapX == raw.b_mapX && after.b_mapY == raw.b_mapY &&
             after.c_cell == raw.c_cell && after.c_effect == raw.c_effect &&
             f.world.timeline.nativePool.firstUnusedIndex == poolBefore.firstUnusedIndex &&
             !memcmp(f.world.timeline.nativePool.pc34FreeNext, poolBefore.pc34FreeNext,
                     sizeof(poolBefore.pc34FreeNext)));
    RT_CHECK(clock_to(105) && dispatch_damage() == 0 && f.world.pc34ChampionDamageEvents[0].active);
    RT_CHECK(clock_to(107) && dispatch_damage() == 1 && hidden_emissions(0) == 1 &&
             !DM1_PC34_C12_HasState(&f.world) && !f.world.timeline.count &&
             f.world.timeline.nativePool.firstUnusedIndex == physical && DM1_PC34_C12_Validate(&f.world));
    return 1;
}
static int test_full_queue_initial_failure_existing_update(void)
{
    int physical;
    struct DM1_Event_V1 raw;
    struct TimelineEvent_Compat host;
    struct DM1_EventQueue_V1 pool;
    RT_CHECK(damage_fixture(2));
    for (int i = 0; i < 2; ++i)
        RT_CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&f.world, 0));
    pool = f.world.timeline.nativePool;
    apply_damage(0, 7, 0);
    RT_CHECK(f.world.pc34NativeTimelineFault && !DM1_PC34_C12_HasState(&f.world) &&
             result.emissionCount == 0 && !memcmp(&pool, &f.world.timeline.nativePool, sizeof(pool)));
    /* HP application is an authentic earlier F0320 side effect; no fake
     * rollback is required when the mandatory new C12 cannot be allocated. */
    RT_CHECK(f.world.party.champions[0].hp.current == 93);
    RT_CHECK(damage_fixture(4));
    for (int i = 0; i < 3; ++i)
        RT_CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&f.world, 0));
    apply_damage(0, 3, 0); physical = f.world.pc34ChampionDamageEvents[0].physicalSlot;
    RT_CHECK(f.world.timeline.count == 4 && physical == 3 && clock_to(102));
    pool = f.world.timeline.nativePool;
    apply_damage(0, 4, 0);
    RT_CHECK(!f.world.pc34NativeTimelineFault && f.world.timeline.count == 4 &&
             f.world.pc34ChampionDamageEvents[0].physicalSlot == physical &&
             F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline, physical, &raw, &host) &&
             DM1_MAP_TIME_TIME(raw.map_time) == 107 &&
             pool.firstUnusedIndex == f.world.timeline.nativePool.firstUnusedIndex &&
             !memcmp(pool.pc34FreeNext, f.world.timeline.nativePool.pc34FreeNext, sizeof(pool.pc34FreeNext)));
    return 1;
}
static int test_dead_owner_cleared_by_actual_pop(void)
{
    RT_CHECK(damage_fixture(8));
    f.world.party.championCount = 2;
    f.world.party.champions[1].present = 1;
    f.world.party.champions[1].hp.current = f.world.party.champions[1].hp.maximum = 100;
    apply_damage(0, 3, 0); RT_CHECK(f.world.pc34ChampionDamageEvents[0].active);
    RT_CHECK(clock_to(101)); apply_damage(0, 200, 0);
    RT_CHECK(f.world.party.champions[0].hp.current == 0 && !f.world.partyDead &&
             f.world.pc34ChampionDamageEvents[0].active);
    RT_CHECK(clock_to(105) && dispatch_damage() == 1 && !DM1_PC34_C12_HasState(&f.world) &&
             hidden_emissions(0) == 1 && !f.world.pc34NativeTimelineFault);
    return 1;
}
static int test_equal_time_and_corrupt_future_fences(void)
{
    struct DM1_Event_V1 raw;
    struct TimelineEvent_Compat host;
    static ResidentTpFixture before;
    static unsigned char wire[262144];
    DM1RuntimeContext_Compat context;
    uint32_t hash;
    int written = -1, expectedSound;
    RT_CHECK(damage_fixture(8));
    RT_CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&f.world, 0));
    apply_damage(0, 3, 0);
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline, 0, &raw, &host));
    expectedSound = host.aux0;
    raw.map_time = DM1_MAP_TIME_MAKE(0, 105); host.fireAtTick = 105;
    RT_CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(&f.world.timeline, 0, &raw, &host, 1));
    RT_CHECK(clock_to(105));
    memset(&context, 0, sizeof(context));
    context.projectileSourceProfileBound = 1; context.projectileSourceProfile = DM1_F0216_SOURCE_PC34;
    memset(&result, 0, sizeof(result));
    {
        int dispatched = F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world, &result, &context);
        /* C20 publishes the source sound receipt for M11; it does not call
         * the synchronous F0064 context callback. Observe actual emissions
         * to prove equal-time Type20 precedes Type12 in the physical heap. */
        RT_CHECK(dispatched == 2 && !f.world.pc34NativeTimelineFault && hidden_emissions(0) == 1 &&
                 result.emissionCount == 2 && result.emissions[0].kind == EMIT_SOUND_REQUEST &&
                 result.emissions[0].payload[0] == expectedSound &&
                 result.emissions[1].kind == EMIT_CHAMPION_DAMAGE_HIDDEN &&
                 result.emissions[1].payload[0] == 0);
    }
    RT_CHECK(damage_fixture(8)); apply_damage(0, 3, 0);
    RT_CHECK(F0891_ORCH_WorldHash_Compat(&f.world, &hash) && hash != 0 &&
             !F0897_WORLD_Serialize_Compat(&f.world, wire, (int)sizeof(wire), &written));
    ++f.world.pc34ChampionDamageEvents[0].sourceEvent.priority;
    f.world.pc34M10ProjectileDispatchTick = 100; f.world.pc34M10ProjectileDispatchMask = 0;
    before = f;
    RT_CHECK(!DM1_PC34_C12_Validate(&f.world) && !F0891_ORCH_WorldHash_Compat(&f.world, &hash));
    memset(&result, 0, sizeof(result));
    RT_CHECK(F0884_ORCH_EndSourceInputPhase_Compat(&f.world, &result) == ORCH_FAIL &&
             !memcmp(&before, &f, sizeof(f)));
    return 1;
}

static int test_otherwise_exportable_compact_world_rejects_native(void)
{
    static struct GameWorld_Compat exportWorld;
    static unsigned char output[SAVEGAME_PC34_MAX_FILE_SIZE], beforeOutput[SAVEGAME_PC34_MAX_FILE_SIZE];
    int written;
    memset(&exportWorld, 0, sizeof(exportWorld));
    exportWorld.party.championCount = 1;
    exportWorld.party.champions[0].present = 1;
    exportWorld.party.champions[0].portraitIndex = 7;
    exportWorld.party.champions[0].hp.current = 44;
    exportWorld.party.champions[0].hp.maximum = 55;
    memcpy(exportWorld.party.champions[0].name, "WUUF", 4);
    RT_CHECK(F0720_TIMELINE_Init_Compat(&exportWorld.timeline, 0));
    /* Both positive controls must succeed first. An incomplete world that
     * fails export later cannot establish the native-backend admission gate. */
    RT_CHECK(F0802_SAVEGAME_ExportPC34FromWorld_Compat(&exportWorld, 0x1234,
        output, (int)sizeof(output), &written) == SAVEGAME_PC34_OK && written > 0);
    RT_CHECK(F0803_SAVEGAME_ExportVanillaPC34FromWorld_Compat(&exportWorld, 0x1234,
        output, (int)sizeof(output), &written) == SAVEGAME_PC34_OK && written > 0);
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&exportWorld.timeline, 0, 8));
    memset(output, 0x5a, sizeof(output)); memcpy(beforeOutput, output, sizeof(output));
    written = -1;
    RT_CHECK(F0802_SAVEGAME_ExportPC34FromWorld_Compat(&exportWorld, 0x1234,
        output, (int)sizeof(output), &written) != SAVEGAME_PC34_OK &&
        !memcmp(beforeOutput, output, sizeof(output)));
    written = -1;
    RT_CHECK(F0803_SAVEGAME_ExportVanillaPC34FromWorld_Compat(&exportWorld, 0x1234,
        output, (int)sizeof(output), &written) != SAVEGAME_PC34_OK &&
        !memcmp(beforeOutput, output, sizeof(output)));
    return 1;
}

static int test_repair_heap_preserves_unrelated_native_c14(void)
{
    struct DM1_Event_V1 raw, projectileSource;
    struct TimelineEvent_Compat host, projectilePayload;
    struct DungeonProjectile_Compat typed;
    struct ProjectileInstance_Compat live;
    unsigned char bytes[8];
    int head;
    RT_CHECK(damage_fixture(12));
    for (int i = 0; i < 7; ++i)
        RT_CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&f.world, 0));
    apply_damage(0, 3, 0);
    RT_CHECK(f.world.pc34ChampionDamageEvents[0].physicalSlot == 7);
    for (int i = 0; i < 7; ++i)
        RT_CHECK(F0734_TIMELINE_NativeRemove_Compat(&f.world.timeline, i, NULL, NULL));
    RT_CHECK(rt_launch(&f) && f.c14.eventIndex == 6);
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline, 6, &projectileSource, &projectilePayload));
    projectileSource.map_time = DM1_MAP_TIME_MAKE(1, 300); projectilePayload.fireAtTick = 300;
    RT_CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(&f.world.timeline, 6, &projectileSource, &projectilePayload, 1));
    f.world.projectiles.entries[0].scheduledAtTick = 300;
    typed = f.c14; live = f.world.projectiles.entries[0]; memcpy(bytes, f.rawC14, sizeof(bytes));
    RT_CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&f.world, 0));
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline, 5, &raw, &host));
    raw.map_time = DM1_MAP_TIME_MAKE(0, 106); host.fireAtTick = 106;
    RT_CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(&f.world.timeline, 5, &raw, &host, 1));
    RT_CHECK(F0735_TIMELINE_NativePeek_Compat(&f.world.timeline, &head, &raw, &host) && head == 7 && clock_to(102));
    apply_damage(0, 4, 0);
    RT_CHECK(F0735_TIMELINE_NativePeek_Compat(&f.world.timeline, &head, &raw, &host) && head == 5 &&
             f.world.pc34ChampionDamageEvents[0].physicalSlot == 7 && 7 > f.world.timeline.count &&
             F0890g_ORCH_ValidateF0218ImpactOwner_Compat(&f.world, 0));
    RT_CHECK(clock_to(107) && dispatch_damage() == 2 && hidden_emissions(0) == 1);
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline, 6, &raw, &host) &&
             !memcmp(&raw, &projectileSource, sizeof(raw)) && !memcmp(&host, &projectilePayload, sizeof(host)) &&
             !memcmp(&typed, &f.c14, sizeof(typed)) && !memcmp(bytes, f.rawC14, sizeof(bytes)) &&
             !memcmp(&live, &f.world.projectiles.entries[0], sizeof(live)) &&
             F0890g_ORCH_ValidateF0218ImpactOwner_Compat(&f.world, 0));
    return 1;
}

static int test_same_phase_mixed_pending_aggregation(void)
{
    static struct TimelineQueue_Compat controlQueue;
    struct DM1ChampionDamageEventOwnerPc34_Compat controlOwner, oldOwner;
    RT_CHECK(damage_fixture(8));
    f.world.pendingChampionCombat[0].damageApplied = 12;
    f.world.pendingChampionCombat[0].woundMaskAdded = COMBAT_WOUND_TORSO | COMBAT_WOUND_HEAD;
    memset(&result, 0, sizeof(result)); F0889_ORCH_ApplyPendingDamage_Compat(&f.world, &result);
    controlQueue = f.world.timeline; controlOwner = f.world.pc34ChampionDamageEvents[0];
    RT_CHECK(damage_fixture(8));
    f.world.pendingChampionCombat[0].damageApplied = 5;
    f.world.pendingChampionCombat[0].woundMaskAdded = COMBAT_WOUND_TORSO;
    f.world.pendingCombat.damageApplied = 7; f.world.pendingCombat.woundMaskAdded = COMBAT_WOUND_HEAD;
    memset(&result, 0, sizeof(result)); F0889_ORCH_ApplyPendingDamage_Compat(&f.world, &result);
    RT_CHECK(f.world.party.champions[0].hp.current == 88 &&
             f.world.party.champions[0].wounds == (COMBAT_WOUND_TORSO | COMBAT_WOUND_HEAD) &&
             result.emissionCount == 1 && result.emissions[0].payload[2] == 12 &&
             !memcmp(&controlQueue, &f.world.timeline, sizeof(controlQueue)) &&
             !memcmp(&controlOwner, &f.world.pc34ChampionDamageEvents[0], sizeof(controlOwner)) &&
             !f.world.pendingCombat.damageApplied && !f.world.pendingChampionCombat[0].damageApplied);
    RT_CHECK(damage_fixture(8));
    f.world.party.championCount = 2; f.world.party.champions[1].present = 1;
    f.world.party.champions[1].hp.current = f.world.party.champions[1].hp.maximum = 100;
    f.world.pendingChampionCombat[0].damageApplied = 40; f.world.pendingCombat.damageApplied = 70;
    memset(&result, 0, sizeof(result)); F0889_ORCH_ApplyPendingDamage_Compat(&f.world, &result);
    RT_CHECK(f.world.party.champions[0].hp.current == 0 && !f.world.partyDead &&
             !DM1_PC34_C12_HasState(&f.world) && !f.world.timeline.count && !f.world.pc34NativeTimelineFault);
    RT_CHECK(damage_fixture(8));
    f.world.party.championCount = 2; f.world.party.champions[1].present = 1;
    f.world.party.champions[1].hp.current = f.world.party.champions[1].hp.maximum = 100;
    apply_damage(0, 3, 0); oldOwner = f.world.pc34ChampionDamageEvents[0];
    RT_CHECK(clock_to(101));
    f.world.pendingChampionCombat[0].damageApplied = 40; f.world.pendingCombat.damageApplied = 70;
    memset(&result, 0, sizeof(result)); F0889_ORCH_ApplyPendingDamage_Compat(&f.world, &result);
    RT_CHECK(f.world.party.champions[0].hp.current == 0 &&
             !memcmp(&oldOwner, &f.world.pc34ChampionDamageEvents[0], sizeof(oldOwner)) &&
             clock_to(105) && dispatch_damage() == 1 && hidden_emissions(0) == 1 &&
             !DM1_PC34_C12_HasState(&f.world));
    return 1;
}

static int test_actual_pending_output_admission(void)
{
    static struct TickResult_Compat outputBefore;
    static struct GameWorld_Compat worldBefore;
    struct TimelineQueue_Compat queueBefore;
    struct RngState_Compat rng;
    for (int mode = 0; mode < 3; ++mode) {
        RT_CHECK(damage_fixture(8));
        if (mode == 2) {
            f.world.party.championCount = 2; f.world.party.champions[1].present = 1;
            f.world.party.champions[1].hp.current = f.world.party.champions[1].hp.maximum = 100;
            f.world.pendingChampionCombat[0].damageApplied = 40;
            f.world.pendingCombat.damageApplied = 70;
            f.world.pendingChampionCombat[1].damageApplied = 7;
        } else f.world.pendingChampionCombat[0].damageApplied = 7;
        memset(&result, 0x5a, sizeof(result));
        result.emissionCount = mode == 2 ? TICK_EMISSION_CAPACITY - 2 : TICK_EMISSION_CAPACITY;
        RT_CHECK(f.world.party.activeChampionIndex == 0 && DM1_PC34_C12_Validate(&f.world));
        outputBefore = result; queueBefore = f.world.timeline; rng = f.world.masterRng;
        worldBefore = f.world;
        F0889_ORCH_ApplyPendingDamage_Compat(&f.world, mode == 0 ? NULL : &result);
        worldBefore.pc34NativeTimelineFault = 1;
        RT_CHECK(!memcmp(&worldBefore, &f.world, sizeof(worldBefore)));
        RT_CHECK(f.world.pc34NativeTimelineFault && !DM1_PC34_C12_HasState(&f.world) &&
                 f.world.party.champions[0].hp.current == 100 &&
                 (mode != 2 || f.world.party.champions[1].hp.current == 100) &&
                 !memcmp(&queueBefore, &f.world.timeline, sizeof(queueBefore)) &&
                 !memcmp(&rng, &f.world.masterRng, sizeof(rng)) &&
                 !memcmp(&outputBefore, &result, sizeof(result)) && !f.world.partyDead);
    }
    /* Exactly three slots cover merged lethal hero0's damage/down plus
     * hero1's damage. C12 is mandatory only for the surviving hero1. */
    RT_CHECK(damage_fixture(8));
    f.world.party.championCount = 2; f.world.party.champions[1].present = 1;
    f.world.party.champions[1].hp.current = f.world.party.champions[1].hp.maximum = 100;
    f.world.pendingChampionCombat[0].damageApplied = 40; f.world.pendingCombat.damageApplied = 70;
    f.world.pendingChampionCombat[1].damageApplied = 7;
    memset(&result, 0, sizeof(result)); result.emissionCount = TICK_EMISSION_CAPACITY - 3;
    RT_CHECK(f.world.party.activeChampionIndex == 0 && DM1_PC34_C12_Validate(&f.world));
    F0889_ORCH_ApplyPendingDamage_Compat(&f.world, &result);
    RT_CHECK(!f.world.pc34NativeTimelineFault && f.world.party.champions[0].hp.current == 0 &&
             f.world.party.champions[1].hp.current == 93 && result.emissionCount == TICK_EMISSION_CAPACITY &&
             result.emissions[TICK_EMISSION_CAPACITY - 3].kind == EMIT_CHAMPION_DAMAGED &&
             result.emissions[TICK_EMISSION_CAPACITY - 3].payload[2] == 110 &&
             result.emissions[TICK_EMISSION_CAPACITY - 2].kind == EMIT_CHAMPION_DOWN &&
             result.emissions[TICK_EMISSION_CAPACITY - 1].kind == EMIT_CHAMPION_DAMAGED &&
             result.emissions[TICK_EMISSION_CAPACITY - 1].payload[0] == 1 &&
             !f.world.pc34ChampionDamageEvents[0].active && f.world.pc34ChampionDamageEvents[1].active &&
             f.world.timeline.count == 1 && DM1_PC34_C12_Validate(&f.world));
    return 1;
}

int main(void)
{
    /* F0320 consumes pending wounds before testing the damage total,
     * including for a dead roster member. No C12 or damage output. */
    if (!damage_fixture(8)) return 1;
    f.world.party.championCount = 2;
    f.world.party.champions[1].present = 1;
    f.world.pendingChampionCombat[0].woundMaskAdded = 0x0002;
    f.world.pendingChampionCombat[1].woundMaskAdded = 0x0010;
    F0889_ORCH_ApplyPendingDamage_Compat(&f.world, NULL);
    RT_CHECK(!f.world.pc34NativeTimelineFault &&
        (f.world.party.champions[0].wounds & 0x0002) &&
        (f.world.party.champions[1].wounds & 0x0010) &&
        !f.world.pendingChampionCombat[0].woundMaskAdded &&
        !f.world.pendingChampionCombat[1].woundMaskAdded &&
        f.world.party.champions[0].hp.current == 100 &&
        !f.world.pc34ChampionDamageEvents[0].active);
    if (!test_actual_pending_output_admission() ||
        !test_same_phase_mixed_pending_aggregation() ||
        !test_repair_heap_preserves_unrelated_native_c14() ||
        !test_otherwise_exportable_compact_world_rejects_native() ||
        !test_equal_time_and_corrupt_future_fences() ||
        !test_actual_sparse_update_and_dispatch() ||
        !test_full_queue_initial_failure_existing_update() ||
        !test_dead_owner_cleared_by_actual_pop()) return 1;
    puts("PASS native F0889/C12 physical damage-display lifetime");
    return 0;
}
