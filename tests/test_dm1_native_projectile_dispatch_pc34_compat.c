/* Source-shaped native dispatch regression, not original-media evidence.
 * TIMELINE.C F0239:678-679 frees the physical EVENT before dispatch.
 * PROJEXPL.C F0219:687-762 changes C48 to C49, performs the normal motion
 * without C49's impact/energy pass, and writes F0238's returned slot to C14.
 */
#define main unused_native_projectile_birth_main
#include "test_dm1_native_projectile_birth_pc34_compat.c"
#undef main
#include "dm1_v1_projectile_impact_attack_f0216_pc34_compat.h"
#include "dm1_v1_c25_owner_receipt_pc34_compat.h"
#include "csb_v1_projectile_speed_pc34_compat.h"

static DM1RuntimeContext_Compat source_context(void)
{
    DM1RuntimeContext_Compat context;
    memset(&context, 0, sizeof(context));
    context.projectileSourceProfileBound = 1;
    context.projectileSourceProfile = DM1_F0216_SOURCE_PC34;
    return context;
}

static int advance_fixture_clock(unsigned tick)
{
    if (tick < f.world.timeline.nowTick ||
        !F0724_TIMELINE_Tick_Compat(
            &f.world.timeline, tick - f.world.timeline.nowTick)) return 0;
    f.world.gameTick = tick;
    return f.world.timeline.nowTick == tick &&
           f.world.timeline.nativePool.gameTick == tick;
}

static int square_owner_count(int x, int y, unsigned short wanted)
{
    unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
        &f.dungeon, &f.things, 0, x, y);
    int count = 0;
    if (thing == THING_NONE) return 0;
    for (int guard = 0; guard < 8 && thing != THING_NONE &&
         thing != THING_ENDOFLIST; ++guard) {
        count += thing == wanted;
        thing = F0512_DUNGEON_GetThingNext_Compat(&f.things, thing);
    }
    return thing == THING_ENDOFLIST ? count : -1;
}

static int owner_matches_flight(int physical, int type, unsigned tick,
                               int x, int y, int cell, int energy, int attack)
{
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    const struct ProjectileInstance_Compat *live = &f.world.projectiles.entries[0];
    unsigned short thing = (unsigned short)((THING_TYPE_PROJECTILE << 10) |
                                            (cell << 14));
    unsigned short motion = (unsigned short)(x | (y << 5) | (1 << 10) |
                                              (3 << 12));
    if (!F0731_TIMELINE_NativeSlotLookup_Compat(
            &f.world.timeline, physical, &source, &payload) ||
        source.type != type || source.priority != 0 ||
        source.map_time != DM1_MAP_TIME_MAKE(0, tick) ||
        source.b_mapX != (unsigned char)thing ||
        source.b_mapY != (unsigned char)(thing >> 8) ||
        source.c_cell != (unsigned char)motion ||
        source.c_effect != (unsigned char)(motion >> 8) ||
        payload.kind != TIMELINE_EVENT_PROJECTILE_MOVE ||
        payload.fireAtTick != tick || payload.mapIndex != 0 ||
        payload.mapX != x || payload.mapY != y || payload.cell != cell ||
        payload.aux0 != 0 || payload.aux1 != thing || payload.aux2 != type ||
        payload.aux4 != 0 ||
        f.c14[0].eventIndex != physical ||
        read_u16(f.rawC14[0] + 6) != physical ||
        f.c14[0].next != THING_ENDOFLIST ||
        read_u16(f.rawC14[0]) != THING_ENDOFLIST ||
        f.c14[0].slot != 0xff83 || read_u16(f.rawC14[0] + 2) != 0xff83 ||
        f.c14[0].kineticEnergy != energy || f.rawC14[0][4] != energy ||
        f.c14[0].attack != attack || f.rawC14[0][5] != attack ||
        !live->reserved3 || live->slotIndex != 0 || live->reserved1 != 0xff83 ||
        live->mapIndex != 0 || live->mapX != x || live->mapY != y ||
        live->cell != cell || live->direction != 1 || live->stepEnergy != 3 ||
        live->kineticEnergy != energy || live->attack != attack ||
        live->scheduledAtTick != (int)tick ||
        live->firstMoveGraceFlag != (type == DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS))
        return 0;
    for (int sx = 0; sx < 2; ++sx) {
        for (int sy = 0; sy < 2; ++sy) {
            if (square_owner_count(sx, sy, thing) != (sx == x && sy == y))
                return 0;
            /* A relink must remove the old cell-bit alias as well. */
            for (int otherCell = 0; otherCell < 4; ++otherCell) {
                unsigned short otherThing = (unsigned short)(
                    (THING_TYPE_PROJECTILE << 10) | (otherCell << 14));
                if (otherCell != cell &&
                    square_owner_count(sx, sy, otherThing) != 0) return 0;
            }
        }
    }
    return 1;
}

/* Preserve an unrelated physical C20 beyond the two flight deadlines. This
 * constructed fixture uses the real F0230 producer for its source fields,
 * then the explicit F0737/F0236 placement operation to move its test clock.
 * It does not claim that F0230 itself schedules a five-tick hurt sound. */
static int prepare_sparse_flight(int *outC20Slot,
                                 struct DM1_Event_V1 *outC20Source,
                                 struct TimelineEvent_Compat *outC20Payload)
{
    struct ProjectileCreateInput_Compat launch;
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    int runtimeSlot = -1;
    if (!init_fixture(8, 3) || !schedule_real_c20_fillers()) return 0;
    csb_v1_projectile_speed_normalization_set(0); /* Explicit PC34 policy. */
    /* Avoid a current-cell champion impact on the second C49. */
    f.world.party.mapX = 0;
    f.world.party.mapY = 1;
    make_launch(&launch, 1, 0);
    if (!F0212_ORCH_CreateSourceProjectile_Compat(
            &f.world, &launch, &runtimeSlot) || runtimeSlot != 0 ||
        !owner_matches_flight(3, DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS,
                              101, 0, 0, 1, 72, 44)) return 0;
    if (!F0734_TIMELINE_NativeRemove_Compat(&f.world.timeline, 0, NULL, NULL) ||
        !F0734_TIMELINE_NativeRemove_Compat(&f.world.timeline, 1, NULL, NULL) ||
        !F0731_TIMELINE_NativeSlotLookup_Compat(
            &f.world.timeline, 2, &source, &payload)) return 0;
    source.map_time = DM1_MAP_TIME_MAKE(0, 105);
    payload.fireAtTick = 105;
    if (!F0737_TIMELINE_NativeUpdateSlot_Compat(
            &f.world.timeline, 2, &source, &payload, 1) ||
        f.world.timeline.count != 2 || f.c14[0].eventIndex != 3) return 0;
    *outC20Slot = 2;
    *outC20Source = source;
    *outC20Payload = payload;
    return 1;
}

static int unchanged_c20(int physical, const struct DM1_Event_V1 *expected,
                         const struct TimelineEvent_Compat *expectedPayload)
{
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    return F0731_TIMELINE_NativeSlotLookup_Compat(
               &f.world.timeline, physical, &source, &payload) &&
           source.map_time == expected->map_time && source.type == expected->type &&
           source.priority == expected->priority &&
           source.b_mapX == expected->b_mapX && source.b_mapY == expected->b_mapY &&
           source.c_cell == expected->c_cell && source.c_effect == expected->c_effect &&
           !memcmp(&payload, expectedPayload, sizeof(payload));
}

static int test_actual_c48_and_c49_dispatch(void)
{
    DM1RuntimeContext_Compat context = source_context();
    struct TickResult_Compat result;
    struct DM1_Event_V1 c20;
    struct TimelineEvent_Compat c20Payload;
    int c20Slot;
    CHECK(prepare_sparse_flight(&c20Slot, &c20, &c20Payload));

    CHECK(advance_fixture_clock(101));
    memset(&result, 0, sizeof(result));
    CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(
        &f.world, &result, &context) == 1);
    CHECK(f.world.timeline.count == 2);
    /* F0239 frees slot3 before F0219, so F0238 reuses that LIFO head.
     * C48 ignores current hits/decay, but still crosses east and flips 1->0. */
    CHECK(owner_matches_flight(3, DM1_EVENT_MOVE_PROJECTILE,
                               102, 1, 0, 0, 72, 44));
    CHECK(unchanged_c20(c20Slot, &c20, &c20Payload));

    CHECK(advance_fixture_clock(102));
    memset(&result, 0, sizeof(result));
    CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(
        &f.world, &result, &context) == 1);
    CHECK(f.world.timeline.count == 2);
    /* C49 now subtracts StepEnergy from energy/attack. Cell0 does not
     * cross east, so this remains safely within the 2x2 map and flips0->1. */
    CHECK(owner_matches_flight(3, DM1_EVENT_MOVE_PROJECTILE,
                               103, 1, 0, 1, 69, 41));
    CHECK(unchanged_c20(c20Slot, &c20, &c20Payload));
    return 0;
}

static int test_current_c49_wall_impact_reuses_slot_for_c25(void)
{
    DM1RuntimeContext_Compat context = source_context();
    struct ProjectileCreateInput_Compat launch;
    struct TickResult_Compat result;
    struct DM1_Event_V1 c20, source;
    struct TimelineEvent_Compat c20Payload, payload;
    static struct DungeonExplosion_Compat c15;
    static unsigned char rawC15[4];
    unsigned short c15Thing;
    unsigned char priority;
    const unsigned short c14Thing = (THING_TYPE_PROJECTILE << 10) | (1u << 14);
    int runtimeSlot = -1;
    uint32_t hash, repeatHash, fingerprint;

    CHECK(init_fixture(8, 3));
    csb_v1_projectile_speed_normalization_set(0);
    CHECK(schedule_real_c20_fillers());
    f.world.party.mapX = 0;
    f.world.party.mapY = 1; /* No party at the impact's source (0,0). */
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

    /* F0212 launcher C49 enters the actual F0219 decay/impact branch.
     * The destination (1,0) is a real wall inside this 2x2 fixture, not an
     * out-of-bounds stand-in; F0217/F0213 place C15 at source (0,0). */
    make_launch(&launch, 0, 0);
    launch.subtype = PROJECTILE_SUBTYPE_FIREBALL;
    launch.associatedThing = 0xff80;
    launch.attackTypeCode = COMBAT_ATTACK_FIRE;
    f.squares[2] = (unsigned char)(DUNGEON_ELEMENT_WALL << 5);
    CHECK(F0212_ORCH_CreateSourceProjectile_Compat(
        &f.world, &launch, &runtimeSlot));
    CHECK(runtimeSlot == 0 && f.c14[0].eventIndex == 3 &&
          read_u16(f.rawC14[0] + 6) == 3 &&
          f.c14[0].next == THING_ENDOFLIST &&
          read_u16(f.rawC14[0]) == THING_ENDOFLIST &&
          square_owner_count(0, 0, c14Thing) == 1);
    CHECK(F0734_TIMELINE_NativeRemove_Compat(&f.world.timeline, 0, NULL, NULL));
    CHECK(F0734_TIMELINE_NativeRemove_Compat(&f.world.timeline, 1, NULL, NULL));
    CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
        &f.world.timeline, 2, &c20, &c20Payload));
    c20.map_time = DM1_MAP_TIME_MAKE(0, 105);
    c20Payload.fireAtTick = 105;
    CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(
        &f.world.timeline, 2, &c20, &c20Payload, 1));
    CHECK(advance_fixture_clock(101));
    memset(&result, 0, sizeof(result));
    CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(
        &f.world, &result, &context) == 1);

    /* PROJEXPL.C F0217:565-585 creates the fireball C15 with post-decay
     * KineticEnergy69; F0213 then publishes its actual C25 at T102. F0239
     * already freed slot3, so that exact slot is reused. A host-added F0214
     * on the current C14's stale EventIndex would wrongly delete this C25.
     * This observes the completed native transaction; no test callback
     * fabricates or samples an intermediate F0215 state. */
    CHECK(f.world.timeline.count == 2);
    CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
        &f.world.timeline, 3, &source, &payload));
    CHECK(source.type == DM1_EVENT_EXPLOSION && source.priority == 0 &&
          source.map_time == DM1_MAP_TIME_MAKE(0, 102) &&
          source.b_mapX == 0 && source.b_mapY == 0 &&
          payload.kind == TIMELINE_EVENT_EXPLOSION_ADVANCE &&
          payload.fireAtTick == 102 && payload.mapIndex == 0 &&
          payload.mapX == 0 && payload.mapY == 0 && payload.cell == 1);
    CHECK(dm1_v1_c25_owner_receipt_unpack_pc34(
        payload.aux4, &c15Thing, &priority));
    CHECK(priority == 0 && c15Thing ==
          (unsigned short)((THING_TYPE_EXPLOSION << 10) | (1u << 14)) &&
          (unsigned short)(source.c_cell | ((unsigned short)source.c_effect << 8)) == c15Thing);
    CHECK(payload.aux0 == 0 && payload.aux1 == C000_EXPLOSION_FIREBALL &&
          payload.aux2 == 69 && payload.aux3 != 0 &&
          f.world.explosions.count == 1 &&
          f.world.explosions.entries[0].reserved0 &&
          f.world.explosions.entries[0].explosionType == C000_EXPLOSION_FIREBALL &&
          f.world.explosions.entries[0].attack == 69 &&
          f.world.explosions.entries[0].scheduledAtTick == 102);
    CHECK(c15.next == THING_ENDOFLIST && read_u16(rawC15) == THING_ENDOFLIST &&
          c15.type == C000_EXPLOSION_FIREBALL && !c15.centered &&
          rawC15[2] == C000_EXPLOSION_FIREBALL &&
          c15.attack == 69 && rawC15[3] == 69 &&
          square_owner_count(0, 0, c15Thing) == 1 &&
          square_owner_count(1, 0, c15Thing) == 0 &&
          square_owner_count(0, 0, c14Thing) == 0);
    /* F0215 frees C14.Next after materialization but does not rewrite
     * EventIndex. The live mirror is retired while the new C25 survives. */
    CHECK(f.c14[0].next == THING_NONE && read_u16(f.rawC14[0]) == THING_NONE &&
          f.c14[0].eventIndex == 3 && read_u16(f.rawC14[0] + 6) == 3 &&
          f.c14[0].slot == 0xff80 && read_u16(f.rawC14[0] + 2) == 0xff80 &&
          f.c14[0].kineticEnergy == 69 && f.rawC14[0][4] == 69 &&
          f.c14[0].attack == 41 && f.rawC14[0][5] == 41 &&
          !f.world.projectiles.entries[0].reserved3 &&
          f.world.projectiles.entries[0].slotIndex == -1 &&
          f.world.projectiles.count == 0);
    CHECK(f.world.pc34CurrentProjectileEvent.phase == DM1_CURRENT_PROJECTILE_EVENT_NONE);
    CHECK(unchanged_c20(2, &c20, &c20Payload));
    /* The hash-only empty legacy timeline must authenticate C15 against
     * the real sparse queue, retaining the actual explosion fields. */
    CHECK(F0891_ORCH_WorldHash_Compat(&f.world, &hash));
    CHECK(F0891_ORCH_WorldHash_Compat(&f.world, &repeatHash) && repeatHash == hash);
    fingerprint = f.world.explosions.entries[0].sourceC15Fingerprint;
    f.world.explosions.entries[0].sourceC15Fingerprint ^= 1u;
    CHECK(!F0891_ORCH_WorldHash_Compat(&f.world, &repeatHash));
    f.world.explosions.entries[0].sourceC15Fingerprint = fingerprint;
    return 0;
}

static int rejected_without_owner_mutation(const Fixture *before)
{
    return !memcmp(&f.world.timeline, &before->world.timeline,
                   sizeof(f.world.timeline)) &&
           !memcmp(&f.world.projectiles, &before->world.projectiles,
                   sizeof(f.world.projectiles)) &&
           !memcmp(&f.world.masterRng, &before->world.masterRng,
                   sizeof(f.world.masterRng)) &&
           !memcmp(f.c14, before->c14, sizeof(f.c14)) &&
           !memcmp(f.rawC14, before->rawC14, sizeof(f.rawC14)) &&
           !memcmp(f.sft, before->sft, sizeof(f.sft)) &&
           !memcmp(f.squares, before->squares, sizeof(f.squares)) &&
           !memcmp(f.columns, before->columns, sizeof(f.columns));
}

/* A constructed capacity failure at the real F0164/F0163 flight boundary.
 * One occupied square head is enough for the two C14s' shared source chain,
 * but not for a destination head while the second C14 stays at the source.
 * This is a rollback test, not an original dungeon-capacity claim. */
static int test_failed_native_flight_relink_restores_pop(void)
{
    DM1RuntimeContext_Compat context = source_context();
    struct ProjectileCreateInput_Compat launch;
    struct TickResult_Compat result;
    struct DM1_Event_V1 c20, otherSource, afterSource;
    struct TimelineEvent_Compat c20Payload, otherPayload, afterPayload;
    static const struct DM1CurrentProjectileEventPc34_Compat noCurrent = {0};
    static Fixture before;
    const unsigned short firstThing = (THING_TYPE_PROJECTILE << 10) | (1u << 14);
    const unsigned short secondThing = firstThing | 1u;
    int c20Slot, otherPhysical, runtimeSlot = -1;

    CHECK(prepare_sparse_flight(&c20Slot, &c20, &c20Payload));
    make_launch(&launch, 1, 0);
    CHECK(F0212_ORCH_CreateSourceProjectile_Compat(
        &f.world, &launch, &runtimeSlot));
    CHECK(runtimeSlot == 1 && f.c14[0].eventIndex == 3 &&
          f.c14[0].next == secondThing && read_u16(f.rawC14[0]) == secondThing &&
          f.c14[1].next == THING_ENDOFLIST &&
          read_u16(f.rawC14[1]) == THING_ENDOFLIST &&
          square_owner_count(0, 0, firstThing) == 1 &&
          square_owner_count(0, 0, secondThing) == 1);
    otherPhysical = f.c14[1].eventIndex;
    CHECK(otherPhysical != 3 && F0731_TIMELINE_NativeSlotLookup_Compat(
        &f.world.timeline, otherPhysical, &otherSource, &otherPayload));
    otherSource.map_time = DM1_MAP_TIME_MAKE(0, 110);
    otherPayload.fireAtTick = 110;
    CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(
        &f.world.timeline, otherPhysical, &otherSource, &otherPayload, 1));
    f.world.projectiles.entries[1].scheduledAtTick = 110;

    CHECK((f.squares[0] & DUNGEON_SQUARE_MASK_THING_LIST) &&
          !(f.squares[2] & DUNGEON_SQUARE_MASK_THING_LIST) &&
          f.sft[0] == firstThing && f.sft[1] == THING_NONE);
    f.things.squareFirstThingCount = 1;
    f.dungeon.header.squareFirstThingCount = 1;
    CHECK(advance_fixture_clock(101));
    before = f;
    memset(&result, 0, sizeof(result));
    CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(
        &f.world, &result, &context) == 0);

    /* Restoring logical pending events alone is insufficient: this exact
     * comparison includes physical EVENT/C4 order and allocator free history,
     * both C14 records, both runtime owners, raw bytes and compact SFT edits. */
    CHECK(result.emissionCount == 0 && rejected_without_owner_mutation(&before));
    CHECK(f.things.squareFirstThingCount == 1 &&
          f.dungeon.header.squareFirstThingCount == 1 &&
          !f.world.pc34NativeTimelineFault &&
          !memcmp(&f.world.pc34CurrentProjectileEvent, &noCurrent, sizeof(noCurrent)));
    CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
        &f.world.timeline, otherPhysical, &afterSource, &afterPayload));
    CHECK(afterSource.map_time == otherSource.map_time &&
          afterSource.type == otherSource.type &&
          afterSource.priority == otherSource.priority &&
          afterSource.b_mapX == otherSource.b_mapX &&
          afterSource.b_mapY == otherSource.b_mapY &&
          afterSource.c_cell == otherSource.c_cell &&
          afterSource.c_effect == otherSource.c_effect &&
          !memcmp(&afterPayload, &otherPayload, sizeof(afterPayload)) &&
          unchanged_c20(c20Slot, &c20, &c20Payload));
    return 0;
}

static int test_invalid_owner_rejected_before_pop(void)
{
    DM1RuntimeContext_Compat context = source_context();
    struct TickResult_Compat result;
    struct DM1_Event_V1 c20, source;
    struct TimelineEvent_Compat c20Payload, payload;
    static Fixture before;
    int c20Slot;
    for (int fault = 0; fault < 8; ++fault) {
        CHECK(prepare_sparse_flight(&c20Slot, &c20, &c20Payload));
        CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
            &f.world.timeline, 3, &source, &payload));
        if (fault == 0) {
            f.rawC14[0][4] ^= 1; /* Raw energy disagrees with decoded C14. */
        } else if (fault == 1) {
            source.b_mapX ^= 1; /* EVENT.B names a different C14 row. */
            CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(
                &f.world.timeline, 3, &source, &payload, 0));
        } else if (fault == 2) {
            payload.aux0 = 1; /* Sidecar names another runtime owner. */
            CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(
                &f.world.timeline, 3, &source, &payload, 0));
        } else if (fault == 3) {
            f.c14[0].eventIndex = 2; /* Consistent raw/typed, wrong EVENT. */
            f.rawC14[0][6] = 2;
            f.rawC14[0][7] = 0;
        } else if (fault == 4) {
            /* The raw/decoded pair agrees; only the runtime mirror drifts. */
            ++f.world.projectiles.entries[0].kineticEnergy;
        } else if (fault == 5) {
            /* A queued C48 must still own its first-flight grace state. */
            f.world.projectiles.entries[0].firstMoveGraceFlag = 0;
        } else if (fault == 6) {
            /* Keep raw/typed/live/EVENT congruent but orphan the linked
             * C14 by removing its sole physical square-list reference. */
            f.sft[0] = THING_ENDOFLIST;
        } else {
            /* The same C14 row with a different cell alias is not this
             * EVENT.B.Slot's physical floor owner. */
            f.sft[0] = (unsigned short)((THING_TYPE_PROJECTILE << 10) | (2u << 14));
        }
        CHECK(advance_fixture_clock(101));
        before = f;
        memset(&result, 0, sizeof(result));
        CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(
            &f.world, &result, &context) == 0);
        CHECK(result.emissionCount == 0 && rejected_without_owner_mutation(&before));
    }
    return 0;
}

static int test_missing_source_profile_rejected_before_pop(void)
{
    struct TickResult_Compat result;
    struct DM1_Event_V1 c20;
    struct TimelineEvent_Compat c20Payload;
    static Fixture before;
    int c20Slot;
    for (int profileCase = 0; profileCase < 3; ++profileCase) {
        DM1RuntimeContext_Compat context = source_context();
        const DM1RuntimeContext_Compat *contextPtr = &context;
        CHECK(prepare_sparse_flight(&c20Slot, &c20, &c20Payload));
        CHECK(advance_fixture_clock(101));
        if (profileCase == 0) contextPtr = NULL;
        else if (profileCase == 1) context.projectileSourceProfileBound = 0;
        else context.projectileSourceProfile = DM1_F0216_SOURCE_LEGACY;
        before = f;
        memset(&result, 0, sizeof(result));
        CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(
            &f.world, &result, contextPtr) == 0);
        CHECK(result.emissionCount == 0 && rejected_without_owner_mutation(&before));
    }
    return 0;
}

static int test_invalid_empty_pool_rejected(void)
{
    struct TimelineQueue_Compat before, broken;
    struct TickResult_Compat result;
    uint32_t hash;
    CHECK(init_fixture(8, 3));
    CHECK(F0729a_TIMELINE_ValidateNativePC34_Compat(&f.world.timeline));
    before = f.world.timeline;
    broken = before;
    broken.nativePool.pc34FreeNext[broken.nativePool.firstUnusedIndex] =
        (unsigned short)broken.nativePool.firstUnusedIndex;
    CHECK(!F0729a_TIMELINE_ValidateNativePC34_Compat(&broken));
    CHECK(!F0890j_ORCH_CommitNonProjectileTimeline_Compat(&f.world, &broken));
    CHECK(!memcmp(&before, &f.world.timeline, sizeof(before)));
    f.world.timeline = broken;
    CHECK(!F0891_ORCH_WorldHash_Compat(&f.world, &hash));
    f.world.timeline = before;
    f.world.pc34NativeTimelineFault = 1;
    memset(&result, 0, sizeof(result));
    CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&f.world, &result) == -1);
    CHECK(!F0891_ORCH_WorldHash_Compat(&f.world, &hash));
    CHECK(!memcmp(&before, &f.world.timeline, sizeof(before)));
    return 0;
}

int main(void)
{
    CHECK(!test_invalid_empty_pool_rejected());
    CHECK(!test_actual_c48_and_c49_dispatch());
    CHECK(!test_current_c49_wall_impact_reuses_slot_for_c25());
    CHECK(!test_failed_native_flight_relink_restores_pop());
    CHECK(!test_invalid_owner_rejected_before_pop());
    CHECK(!test_missing_source_profile_rejected_before_pop());
    puts("PASS native PC34 F0887/F0219 physical C48/C49 dispatch and owner admission");
    return 0;
}
