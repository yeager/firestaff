/* Native queued F0218 owner admission, using actual F0212-created C14/C49.
 * PROJEXPL.C F0218:621-638 invokes F0217 and then F0214 for a projectile
 * whose C48/C49 is still queued. This differs from F0219's already-popped
 * current EVENT. These are constructed source fixtures, not media evidence.
 */
#define main unused_queued_projectile_birth_main
#include "test_dm1_native_projectile_birth_pc34_compat.c"
#undef main

enum QueuedOwnerFault {
    QUEUED_RAW_ENERGY,
    QUEUED_TYPED_ENERGY,
    QUEUED_LIVE_ENERGY,
    QUEUED_LIVE_SLOT,
    QUEUED_LIVE_ASSOCIATED_THING,
    QUEUED_LIVE_GRACE,
    QUEUED_STALE_EVENT_INDEX,
    QUEUED_FFFF_EVENT_INDEX,
    QUEUED_SOURCE_B_THING,
    QUEUED_SOURCE_C_MOTION,
    QUEUED_SOURCE_TYPE,
    QUEUED_SIDECAR_OWNER,
    QUEUED_SIDECAR_THING,
    QUEUED_SIDECAR_CLOCK,
    QUEUED_SOURCE_PRIORITY,
    QUEUED_MISSING_EVENT,
    QUEUED_SFT_ORPHAN,
    QUEUED_SFT_CELL_ALIAS,
    QUEUED_FAULT_COUNT
};

static const char *queued_fault_name(enum QueuedOwnerFault fault)
{
    static const char *const names[QUEUED_FAULT_COUNT] = {
        "raw-energy", "typed-energy", "live-energy", "live-slot",
        "live-associated-thing", "live-grace", "stale-event-index",
        "ffff-event-index", "source-B-Thing", "source-C-motion",
        "source-type", "sidecar-owner", "sidecar-Thing", "sidecar-clock",
        "source-priority", "missing-event", "SFT-orphan", "SFT-cell-alias"
    };
    return fault >= 0 && fault < QUEUED_FAULT_COUNT ? names[fault] : "unknown";
}

static int prepare_sparse_queued_owner(void)
{
    struct ProjectileCreateInput_Compat launch;
    int runtimeSlot = -1;
    if (!init_fixture(8, 3) || !schedule_real_c20_fillers()) return 0;
    make_launch(&launch, 0, 0);
    if (!F0212_ORCH_CreateSourceProjectile_Compat(
            &f.world, &launch, &runtimeSlot) || runtimeSlot != 0 ||
        !source_owner_at(3, DM1_EVENT_MOVE_PROJECTILE, 0, NULL, NULL)) return 0;
    for (int physical = 0; physical < 3; ++physical) {
        if (!F0734_TIMELINE_NativeRemove_Compat(
                &f.world.timeline, physical, NULL, NULL)) return 0;
    }
    return f.world.timeline.count == 1 &&
           f.c14[0].eventIndex == 3 && read_u16(f.rawC14[0] + 6) == 3 &&
           3 > f.world.timeline.count &&
           source_owner_at(3, DM1_EVENT_MOVE_PROJECTILE, 0, NULL, NULL) &&
           count_square_owner((unsigned short)(
               (THING_TYPE_PROJECTILE << 10) | (1u << 14))) == 1;
}

static int guard_has_result_without_mutation(int owner, int expected)
{
    static Fixture before;
    int actual;
    before = f;
    actual = F0890g_ORCH_ValidateF0218ImpactOwner_Compat(&f.world, owner);
    if (actual != expected) {
        fprintf(stderr, "queued owner%d admission%d, expected%d\n",
                owner, actual, expected);
        return 0;
    }
    if (memcmp(&before, &f, sizeof(f))) {
        fprintf(stderr, "queued owner%d admission mutated the source fixture\n", owner);
        return 0;
    }
    return 1;
}

static int test_valid_sparse_physical_owner(void)
{
    CHECK(prepare_sparse_queued_owner());
    /* A physical index beyond active count remains the genuine queued
     * owner; neither compact ordinal lookup nor eventIndex<count applies. */
    CHECK(guard_has_result_without_mutation(0, 1));
    CHECK(guard_has_result_without_mutation(-1, 0));
    CHECK(guard_has_result_without_mutation(3, 0));
    CHECK(guard_has_result_without_mutation(1, 0)); /* Unallocated C14 row. */
    return 0;
}

static int install_owner_fault(enum QueuedOwnerFault fault)
{
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    int updateEvent = 0;
    if (!F0731_TIMELINE_NativeSlotLookup_Compat(
            &f.world.timeline, 3, &source, &payload)) return 0;
    switch (fault) {
    case QUEUED_RAW_ENERGY:
        f.rawC14[0][4] ^= 1;
        break;
    case QUEUED_TYPED_ENERGY:
        ++f.c14[0].kineticEnergy;
        break;
    case QUEUED_LIVE_ENERGY:
        ++f.world.projectiles.entries[0].kineticEnergy;
        break;
    case QUEUED_LIVE_SLOT:
        f.world.projectiles.entries[0].slotIndex = 1;
        break;
    case QUEUED_LIVE_ASSOCIATED_THING:
        f.world.projectiles.entries[0].reserved1 = 0xff80;
        break;
    case QUEUED_LIVE_GRACE:
        f.world.projectiles.entries[0].firstMoveGraceFlag = 1;
        break;
    case QUEUED_STALE_EVENT_INDEX:
        f.c14[0].eventIndex = 2;
        f.rawC14[0][6] = 2;
        f.rawC14[0][7] = 0;
        break;
    case QUEUED_FFFF_EVENT_INDEX:
        f.c14[0].eventIndex = THING_NONE;
        f.rawC14[0][6] = f.rawC14[0][7] = 0xff;
        break;
    case QUEUED_SOURCE_B_THING:
        source.b_mapX ^= 1; /* A different C14 row, not a map coordinate. */
        updateEvent = 1;
        break;
    case QUEUED_SOURCE_C_MOTION:
        source.c_effect ^= 4; /* Packed direction bit10 disagrees with live. */
        updateEvent = 1;
        break;
    case QUEUED_SOURCE_TYPE:
        source.type = DM1_EVENT_PLAY_SOUND;
        updateEvent = 1;
        break;
    case QUEUED_SIDECAR_OWNER:
        payload.aux0 = 1;
        updateEvent = 1;
        break;
    case QUEUED_SIDECAR_THING:
        payload.aux1 ^= 1;
        updateEvent = 1;
        break;
    case QUEUED_SIDECAR_CLOCK:
        ++payload.fireAtTick;
        updateEvent = 1;
        break;
    case QUEUED_SOURCE_PRIORITY:
        ++source.priority;
        updateEvent = 1;
        break;
    case QUEUED_MISSING_EVENT:
        return F0734_TIMELINE_NativeRemove_Compat(&f.world.timeline, 3, NULL, NULL);
    case QUEUED_SFT_ORPHAN:
        f.sft[0] = THING_ENDOFLIST;
        break;
    case QUEUED_SFT_CELL_ALIAS:
        f.sft[0] = (unsigned short)((THING_TYPE_PROJECTILE << 10) | (2u << 14));
        break;
    default:
        return 0;
    }
    /* Source Type/Priority changes use the explicit source placement
     * operation; sidecar-only disagreement does not acquire an owner. */
    return !updateEvent || F0737_TIMELINE_NativeUpdateSlot_Compat(
        &f.world.timeline, 3, &source, &payload, 1);
}

static int test_malformed_queued_owners_fail_closed(void)
{
    for (int fault = 0; fault < QUEUED_FAULT_COUNT; ++fault) {
        CHECK(prepare_sparse_queued_owner());
        CHECK(install_owner_fault((enum QueuedOwnerFault)fault));
        if (!guard_has_result_without_mutation(0, 0)) {
            fprintf(stderr, "FAIL queued F0218 owner fault: %s\n",
                    queued_fault_name((enum QueuedOwnerFault)fault));
            return 1;
        }
    }
    return 0;
}

typedef struct NativePhaseBoundaryHooks {
    int preludeCalls;
    int afterDamageCalls;
    int audioFlushCalls;
} NativePhaseBoundaryHooks;

static void count_phase_prelude(void *user)
{
    NativePhaseBoundaryHooks *hooks = user;
    ++hooks->preludeCalls;
}

static void count_phase_after_damage(void *user)
{
    NativePhaseBoundaryHooks *hooks = user;
    ++hooks->afterDamageCalls;
}

static int count_phase_audio_flush(void *user, struct GameWorld_Compat *world)
{
    NativePhaseBoundaryHooks *hooks = user;
    ++hooks->audioFlushCalls;
    return world == &f.world;
}

/* GAMELOOP's open-phase boundary advances one source GameTime. Native
 * queue bookkeeping must follow it even when no events are pending. A
 * latched native fault rejects entry before RNG, callbacks or F0320 damage.
 * This uses ordinary phase APIs; no synthetic ownership receipt is minted. */
static int test_native_phase_clock_and_fault_boundary(void)
{
    struct TickResult_Compat result;
    struct TickInput_Compat input;
    DM1RuntimeContext_Compat context;
    DM1SourceSoundRuntime_Compat audio;
    NativePhaseBoundaryHooks hooks;
    static Fixture before;

    CHECK(init_fixture(8, 3));
    for (int champion = 0; champion < 3; ++champion) {
        f.world.party.champions[champion].hp.current = 100;
        f.world.party.champions[champion].hp.maximum = 100;
    }
    CHECK(f.world.gameTick == 100 && f.world.timeline.nowTick == 100 &&
          f.world.timeline.nativePool.gameTick == 100 && f.world.timeline.count == 0);
    for (unsigned tick = 101; tick <= 102; ++tick) {
        memset(&result, 0, sizeof(result));
        CHECK(F0884_ORCH_EndSourceInputPhase_Compat(&f.world, &result) == ORCH_OK);
        CHECK(f.world.gameTick == tick && f.world.timeline.nowTick == tick &&
              f.world.timeline.nativePool.gameTick == tick &&
              result.preTick == tick - 1 && result.postTick == tick);
    }

    /* A real pending-damage payload makes an erroneous late fault check
     * observable independently of the clock and RNG assertions. */
    f.world.pendingChampionCombat[0].damageApplied = 7;
    f.world.pc34NativeTimelineFault = 1;
    before = f;
    memset(&input, 0, sizeof(input));
    input.forcedRngAdvance = 5;
    memset(&result, 0, sizeof(result));
    CHECK(F0884_ORCH_AdvanceOneTick_Compat(&f.world, &input, &result) == ORCH_FAIL);
    CHECK(!memcmp(&before, &f, sizeof(f)));

    memset(&result, 0, sizeof(result));
    CHECK(F0884_ORCH_EndSourceInputPhase_Compat(&f.world, &result) == ORCH_FAIL);
    CHECK(!memcmp(&before, &f, sizeof(f)));

    memset(&hooks, 0, sizeof(hooks));
    memset(&audio, 0, sizeof(audio));
    memset(&context, 0, sizeof(context));
    audio.user = &hooks;
    audio.flushPending = count_phase_audio_flush;
    context.sourceSoundRuntime = &audio;
    memset(&result, 0, sizeof(result));
    CHECK(F0884_ORCH_EndSourceInputPhaseWithContext_Compat(
        &f.world, &result, count_phase_prelude, count_phase_after_damage,
        &hooks, &context) == ORCH_FAIL);
    CHECK(hooks.preludeCalls == 0 && hooks.afterDamageCalls == 0 &&
          hooks.audioFlushCalls == 0 && !memcmp(&before, &f, sizeof(f)));
    return 0;
}

/* A future EVENT is not permission to advance past a rejected native C14
 * census. In particular, F0261 can reject its owner before the due-time
 * branch; the enclosing End must not then accept only the pool and clock. */
static int test_future_malformed_owner_blocks_phase_end(void)
{
    struct TickResult_Compat result;
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    static Fixture before;

    for (int mirror = 0; mirror < 3; ++mirror) {
        CHECK(prepare_sparse_queued_owner());
        for (int champion = 0; champion < 3; ++champion) {
            f.world.party.champions[champion].hp.current = 100;
            f.world.party.champions[champion].hp.maximum = 100;
        }
        CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
            &f.world.timeline, 3, &source, &payload));
        CHECK(f.world.gameTick == 100 && f.world.timeline.nowTick == 100 &&
              f.world.timeline.nativePool.gameTick == 100 &&
              source.type == DM1_EVENT_MOVE_PROJECTILE &&
              DM1_MAP_TIME_TIME(source.map_time) == 101 && payload.fireAtTick == 101);
        CHECK(guard_has_result_without_mutation(0, 1));
        if (mirror == 0) f.rawC14[0][4] ^= 1;
        else if (mirror == 1) ++f.c14[0].kineticEnergy;
        else ++f.world.projectiles.entries[0].kineticEnergy;
        CHECK(guard_has_result_without_mutation(0, 0));

        /* F0887 refreshes these read-only dispatch diagnostics on entry.
         * Normalize them before the snapshot so this oracle detects owner,
         * RNG, pool and phase mutation rather than diagnostic bookkeeping. */
        f.world.pc34M10ProjectileDispatchTick = 100;
        f.world.pc34M10ProjectileDispatchMask = 0;
        before = f;
        memset(&result, 0, sizeof(result));
        CHECK(F0884_ORCH_EndSourceInputPhase_Compat(&f.world, &result) == ORCH_FAIL);
        CHECK(result.emissionCount == 0 && !memcmp(&before, &f, sizeof(f)));
    }
    return 0;
}

int main(void)
{
    CHECK(!test_valid_sparse_physical_owner());
    CHECK(!test_malformed_queued_owners_fail_closed());
    CHECK(!test_native_phase_clock_and_fault_boundary());
    CHECK(!test_future_malformed_owner_blocks_phase_end());
    puts("PASS native queued F0218 physical C14/C49 owner admission");
    return 0;
}
