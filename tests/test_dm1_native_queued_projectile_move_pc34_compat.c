/* Genuine F0212 -> F0267/F0266 -> queued F0218/F0217/F0214, using the
 * physical PC34 EVENT pool. Constructed source fixtures, not media evidence.
 * MOVESENS.C F0266:268-305 checks source leading cells and intermediary
 * destination cells. PROJEXPL.C F0218:621-638 retains the queued EVENT
 * through F0217/F0215, then F0214 removes that exact physical owner.
 */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_v1_f0267_group_physical_pc34_compat.h"
#include "dm1_v1_c25_owner_receipt_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"

static ResidentTpFixture f;

static int no_projectile_receipts(void)
{
    if (f.world.pc34CurrentProjectileEvent.phase != DM1_CURRENT_PROJECTILE_EVENT_NONE ||
        f.world.pc34NativeTimelineFault) return 0;
    for (int i = 0; i < PROJECTILE_LIST_CAPACITY; ++i) {
        if (f.world.pc34QueuedProjectileImpacts[i].phase !=
            DM1_CURRENT_PROJECTILE_EVENT_NONE) return 0;
    }
    return 1;
}

static int same_source_event(const struct DM1_Event_V1 *a,
                             const struct DM1_Event_V1 *b)
{
    return a->map_time == b->map_time && a->type == b->type &&
           a->priority == b->priority && a->b_mapX == b->b_mapX &&
           a->b_mapY == b->b_mapY && a->c_cell == b->c_cell &&
           a->c_effect == b->c_effect;
}

static int square_thing_owners(int x, int y, unsigned short wanted)
{
    unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
        &f.dungeon, &f.things, 0, x, y);
    int owners = 0;
    if (thing == THING_NONE) return 0;
    for (int guard = 0; guard < 32 && thing != THING_NONE &&
         thing != THING_ENDOFLIST; ++guard) {
        owners += thing == wanted;
        thing = F0512_DUNGEON_GetThingNext_Compat(&f.things, thing);
    }
    return thing == THING_ENDOFLIST ? owners : -1;
}

static int prepare_queued_move(int grace, int destination,
                               struct DM1_Event_V1 *outSource,
                               struct TimelineEvent_Compat *outPayload)
{
    struct ProjectileCreateInput_Compat input;
    int slot = -1;
    RT_CHECK(rt_init(&f, 0));
    RT_CHECK(f.world.timeline.count == 0);
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline, 100, 8));
    f.groups[0].creatureType = CREATURE_TYPE_TROLIN;
    rt_group_raw_active(&f, 0);
    f.world.creatureAI[0].creatureType = CREATURE_TYPE_TROLIN;
    f.maps[0].allowedCreatureTypes[0] = CREATURE_TYPE_TROLIN;

    /* This fixture explicitly supplies three live champions for the three
     * actual F0230 hurt requests; no request targets an absent roster slot.
     * The party remains at (2,2), away from either collision square. */
    f.world.party.championCount = 3;
    for (int champion = 0; champion < 3; ++champion) {
        f.world.party.champions[champion].present = 1;
        f.world.party.champions[champion].hp.current = 100;
        f.world.party.champions[champion].hp.maximum = 100;
        RT_CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(
            &f.world, champion));
    }
    RT_CHECK(f.world.timeline.count == 3);
    memset(&input, 0, sizeof(input));
    csb_v1_projectile_speed_normalization_set(0);
    input.category = PROJECTILE_CATEGORY_MAGICAL;
    input.subtype = PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
    input.associatedThing = 0xff83;
    input.ownerKind = grace ? PROJECTILE_OWNER_CHAMPION : PROJECTILE_OWNER_LAUNCHER;
    input.ownerIndex = 0;
    input.mapX = 1;
    input.mapY = destination ? 0 : 1;
    /* Northward leading source cells0/1 map to destination cells3/2
     * in MOVESENS.C F0266:275-279. The centered Trolin owns every cell. */
    input.direction = 0;
    input.cell = destination ? 3 : 0;
    input.firstMoveGraceFlag = grace;
    input.kineticEnergy = 80;
    input.attack = 40;
    input.stepEnergy = 10;
    input.currentTick = 100;
    RT_CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world, &input, &slot));
    RT_CHECK(slot == 0 && f.c14.eventIndex == 3 && rt_read(f.rawC14 + 6) == 3);
    for (int physical = 0; physical < 3; ++physical) {
        RT_CHECK(F0734_TIMELINE_NativeRemove_Compat(
            &f.world.timeline, physical, NULL, NULL));
    }
    RT_CHECK(f.world.timeline.count == 1 && 3 > f.world.timeline.count &&
             f.world.timeline.nativePool.firstUnusedIndex == 2);
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
        &f.world.timeline, 3, outSource, outPayload));
    RT_CHECK(outSource->type == (grace ? DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS :
                                      DM1_EVENT_MOVE_PROJECTILE) &&
             outPayload->kind == TIMELINE_EVENT_PROJECTILE_MOVE &&
             outPayload->aux0 == 0 && outPayload->aux2 == outSource->type &&
             outPayload->fireAtTick == 101 && no_projectile_receipts());
    return 1;
}

static int run_queued_move_case(int grace, int destination)
{
    struct TickResult_Compat result;
    DM1RuntimeContext_Compat context;
    DM1_F0267GroupPhysicalRequestPc34 move;
    struct DM1_Event_V1 beforeSource, source;
    struct TimelineEvent_Compat beforePayload, payload;
    struct ProjectileInstance_Compat beforeLive;
    unsigned short c14Thing, c15Thing;
    unsigned char priority;
    int native = -1;

    RT_CHECK(prepare_queued_move(grace, destination, &beforeSource, &beforePayload));
    beforeLive = f.world.projectiles.entries[0];
    c14Thing = (unsigned short)((THING_TYPE_PROJECTILE << 10) |
                                ((destination ? 3u : 0u) << 14));
    RT_CHECK(square_thing_owners(1, destination ? 0 : 1, c14Thing) == 1);
    memset(&context, 0, sizeof(context));
    context.projectileSourceProfileBound = 1;
    context.projectileSourceProfile = DM1_F0216_SOURCE_PC34;
    memset(&move, 0, sizeof(move));
    memset(&result, 0, sizeof(result));
    move.groupThing = THING_TYPE_GROUP << 10;
    move.sourceMapX = move.sourceMapY = 1;
    move.destinationMapX = 1;
    move.destinationMapY = 0;
    RT_CHECK(F0267_DM1_GROUP_MovePhysicalWithContext_Compat(
        &f.world, &move, &result, &context, &native));
    RT_CHECK(native == 0 && rt_group_owners(&f, 0, 1, 1) == 0 &&
             rt_group_owners(&f, 0, 1, 0) == 1);
    RT_CHECK(f.groups[0].health[0] == 100 && rt_read(f.rawGroups + 6) == 100);
    RT_CHECK(no_projectile_receipts());

    if (grace) {
        /* Whole-square F0266 ignores the pending C48. Moving the group
         * may legitimately alter C14.Next by linking C04 after it, but not
         * the queued EVENT, energy, first-flight state or live projection. */
        RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
            &f.world.timeline, 3, &source, &payload));
        RT_CHECK(same_source_event(&source, &beforeSource) &&
                 !memcmp(&payload, &beforePayload, sizeof(payload)) &&
                 !memcmp(&f.world.projectiles.entries[0], &beforeLive, sizeof(beforeLive)));
        RT_CHECK(f.world.timeline.count == 1 && f.c14.eventIndex == 3 &&
                 rt_read(f.rawC14 + 6) == 3 &&
                 rt_read(f.rawC14) == f.c14.next && f.c14.next != THING_NONE &&
                 f.c14.kineticEnergy == 80 && f.rawC14[4] == 80 &&
                 f.c14.attack == 40 && f.rawC14[5] == 40 &&
                 f.world.projectiles.entries[0].firstMoveGraceFlag == 1 &&
                 f.c15.next == THING_NONE && rt_read(f.rawC15) == THING_NONE &&
                 square_thing_owners(1, destination ? 0 : 1, c14Thing) == 1 &&
                 f.world.timeline.nativePool.firstUnusedIndex == 2);
    } else {
        /* F0217/F0213 publishes the C15/C25 while EVENT3 is still queued.
         * Therefore the actual LIFO allocation uses free slot2, not slot3.
         * F0215 subsequently frees C14.Next; F0214 removes queued slot3
         * after those source effects, leaving C25 on2 and free head3. */
        RT_CHECK(!F0731_TIMELINE_NativeSlotLookup_Compat(
            &f.world.timeline, 3, &source, &payload));
        RT_CHECK(f.world.timeline.count == 1 &&
                 f.world.timeline.nativePool.firstUnusedIndex == 3);
        RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
            &f.world.timeline, 2, &source, &payload));
        RT_CHECK(source.type == DM1_EVENT_EXPLOSION && source.priority == 0 &&
                 source.map_time == DM1_MAP_TIME_MAKE(0, 101) &&
                 source.b_mapX == 1 && source.b_mapY == (destination ? 0 : 1));
        RT_CHECK(payload.kind == TIMELINE_EVENT_EXPLOSION_ADVANCE &&
                 payload.fireAtTick == 101 && payload.mapIndex == 0 &&
                 payload.mapX == 1 && payload.mapY == (destination ? 0 : 1) &&
                 payload.cell == (destination ? 3 : 0) &&
                 payload.aux0 == 0 && payload.aux1 == C003_EXPLOSION_HARM_NON_MATERIAL &&
                 payload.aux2 == 80 && payload.aux3 != 0);
        RT_CHECK(dm1_v1_c25_owner_receipt_unpack_pc34(
            payload.aux4, &c15Thing, &priority));
        RT_CHECK(priority == 0 && THING_GET_TYPE(c15Thing) == THING_TYPE_EXPLOSION &&
                 THING_GET_INDEX(c15Thing) == 0 &&
                 THING_GET_CELL(c15Thing) == (destination ? 3 : 0) &&
                 (unsigned short)(source.c_cell | ((unsigned short)source.c_effect << 8)) == c15Thing);
        RT_CHECK(f.c15.next != THING_NONE && rt_read(f.rawC15) == f.c15.next &&
                 f.c15.type == C003_EXPLOSION_HARM_NON_MATERIAL &&
                 (f.rawC15[2] & 127) == C003_EXPLOSION_HARM_NON_MATERIAL &&
                 f.c15.attack == 80 && f.rawC15[3] == 80 &&
                 square_thing_owners(1, destination ? 0 : 1, c15Thing) == 1);
        RT_CHECK(f.world.explosions.count == 1 &&
                 f.world.explosions.entries[0].reserved0 &&
                 f.world.explosions.entries[0].explosionType == C003_EXPLOSION_HARM_NON_MATERIAL &&
                 f.world.explosions.entries[0].attack == 80);
        RT_CHECK(f.c14.next == THING_NONE && rt_read(f.rawC14) == THING_NONE &&
                 f.c14.eventIndex == 3 && rt_read(f.rawC14 + 6) == 3 &&
                 f.c14.slot == 0xff83 && rt_read(f.rawC14 + 2) == 0xff83 &&
                 !f.world.projectiles.entries[0].reserved3 &&
                 f.world.projectiles.count == 0 &&
                 square_thing_owners(1, destination ? 0 : 1, c14Thing) == 0);
    }
    printf("PASS native queued F0267/F0218 grace%d destination%d sparse EVENT3\n",
           grace, destination);
    return 1;
}

/* PROJEXPL.C F0213:133-135 returns without publishing an explosion when
 * F0166 cannot reserve C15. F0217 still finishes F0215 and F0218 still
 * deletes its queued EVENT with F0214. The occupied C15 below has a real
 * source C25 and runtime owner; this does not seed an orphan/full-pool fake.
 */
static int run_queued_move_with_full_c15_pool(void)
{
    struct ExplosionCreateInput_Compat explosion;
    struct ProjectileCreateInput_Compat launch;
    struct TickResult_Compat result;
    DM1RuntimeContext_Compat context;
    DM1_F0267GroupPhysicalRequestPc34 move;
    struct DM1_Event_V1 beforeSource, source;
    struct TimelineEvent_Compat beforePayload, payload;
    struct DungeonExplosion_Compat beforeC15;
    static struct ExplosionList_Compat beforeExplosions;
    unsigned char beforeRawC15[4];
    unsigned short c15Thing;
    unsigned char priority;
    const unsigned short c14Thing = THING_TYPE_PROJECTILE << 10;
    int native = -1, slot = -1;

    RT_CHECK(rt_init(&f, 0));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline, 100, 8));
    f.groups[0].creatureType = CREATURE_TYPE_TROLIN;
    rt_group_raw_active(&f, 0);
    f.world.creatureAI[0].creatureType = CREATURE_TYPE_TROLIN;
    f.maps[0].allowedCreatureTypes[0] = CREATURE_TYPE_TROLIN;
    f.world.party.championCount = 2;
    for (int champion = 0; champion < 2; ++champion) {
        f.world.party.champions[champion].present = 1;
        f.world.party.champions[champion].hp.current = 100;
        f.world.party.champions[champion].hp.maximum = 100;
    }
    /* (0,0) is an existing corridor away from the party at (2,2) and
     * the group at (1,1). Its harmless HNM burst reaches neither target. */
    memset(&explosion, 0, sizeof(explosion));
    explosion.explosionType = C003_EXPLOSION_HARM_NON_MATERIAL;
    explosion.attack = 1;
    explosion.mapIndex = explosion.mapX = explosion.mapY = 0;
    explosion.cell = 0;
    explosion.currentTick = 100;
    explosion.ownerKind = PROJECTILE_OWNER_CHAMPION;
    explosion.creatorProjectileSlot = -1;
    RT_CHECK(F0887_ORCH_CreateSourceExplosion_Compat(&f.world, &explosion, 0));
    RT_CHECK(f.things.explosionCount == 1 && f.c15.next != THING_NONE &&
             f.world.explosions.count == 1 && f.world.timeline.count == 1);
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
        &f.world.timeline, 0, &beforeSource, &beforePayload));
    RT_CHECK(beforeSource.type == DM1_EVENT_EXPLOSION &&
             beforeSource.map_time == DM1_MAP_TIME_MAKE(0, 101) &&
             beforePayload.kind == TIMELINE_EVENT_EXPLOSION_ADVANCE &&
             beforePayload.aux1 == C003_EXPLOSION_HARM_NON_MATERIAL &&
             beforePayload.aux2 == 1);
    RT_CHECK(dm1_v1_c25_owner_receipt_unpack_pc34(
        beforePayload.aux4, &c15Thing, &priority));
    RT_CHECK(priority == 0 && square_thing_owners(0, 0, c15Thing) == 1);
    for (int champion = 0; champion < 2; ++champion) {
        RT_CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(
            &f.world, champion));
    }
    RT_CHECK(f.world.timeline.count == 3);

    memset(&launch, 0, sizeof(launch));
    csb_v1_projectile_speed_normalization_set(0);
    launch.category = PROJECTILE_CATEGORY_MAGICAL;
    launch.subtype = PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
    launch.associatedThing = 0xff83;
    launch.ownerKind = PROJECTILE_OWNER_LAUNCHER;
    launch.mapX = launch.mapY = 1;
    launch.direction = 0;
    launch.cell = 0;
    launch.kineticEnergy = 80;
    launch.attack = 40;
    launch.stepEnergy = 10;
    launch.currentTick = 100;
    RT_CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world, &launch, &slot));
    RT_CHECK(slot == 0 && f.c14.eventIndex == 3 && rt_read(f.rawC14 + 6) == 3 &&
             square_thing_owners(1, 1, c14Thing) == 1);
    RT_CHECK(F0734_TIMELINE_NativeRemove_Compat(&f.world.timeline, 1, NULL, NULL));
    RT_CHECK(F0734_TIMELINE_NativeRemove_Compat(&f.world.timeline, 2, NULL, NULL));
    RT_CHECK(f.world.timeline.count == 2 &&
             f.world.timeline.nativePool.firstUnusedIndex == 2);
    memcpy(&beforeC15, &f.c15, sizeof(beforeC15));
    memcpy(beforeRawC15, f.rawC15, sizeof(beforeRawC15));
    memcpy(&beforeExplosions, &f.world.explosions, sizeof(beforeExplosions));

    memset(&context, 0, sizeof(context));
    context.projectileSourceProfileBound = 1;
    context.projectileSourceProfile = DM1_F0216_SOURCE_PC34;
    memset(&move, 0, sizeof(move));
    move.groupThing = THING_TYPE_GROUP << 10;
    move.sourceMapX = move.sourceMapY = 1;
    move.destinationMapX = 1;
    move.destinationMapY = 0;
    memset(&result, 0, sizeof(result));
    RT_CHECK(F0267_DM1_GROUP_MovePhysicalWithContext_Compat(
        &f.world, &move, &result, &context, &native));
    RT_CHECK(native == 0 && rt_group_owners(&f, 0, 1, 1) == 0 &&
             rt_group_owners(&f, 0, 1, 0) == 1 &&
             f.groups[0].health[0] == 100 && rt_read(f.rawGroups + 6) == 100);

    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
        &f.world.timeline, 0, &source, &payload));
    RT_CHECK(same_source_event(&source, &beforeSource) &&
             !memcmp(&payload, &beforePayload, sizeof(payload)) &&
             !memcmp(&f.c15, &beforeC15, sizeof(beforeC15)) &&
             !memcmp(f.rawC15, beforeRawC15, sizeof(beforeRawC15)) &&
             !memcmp(&f.world.explosions, &beforeExplosions, sizeof(beforeExplosions)) &&
             square_thing_owners(0, 0, c15Thing) == 1);
    RT_CHECK(!F0731_TIMELINE_NativeSlotLookup_Compat(
        &f.world.timeline, 3, &source, &payload));
    RT_CHECK(f.world.timeline.count == 1 &&
             f.world.timeline.nativePool.firstUnusedIndex == 3 &&
             f.c14.next == THING_NONE && rt_read(f.rawC14) == THING_NONE &&
             f.c14.eventIndex == 3 && rt_read(f.rawC14 + 6) == 3 &&
             !f.world.projectiles.entries[0].reserved3 && f.world.projectiles.count == 0 &&
             square_thing_owners(1, 1, c14Thing) == 0 && no_projectile_receipts());
    RT_CHECK(f.world.gameTick == 100 && f.world.timeline.nowTick == 100 &&
             f.world.timeline.nativePool.gameTick == 100);
    puts("PASS native queued F0218 full C15 pool preserves existing C25 and retires EVENT3");
    return 1;
}

int main(void)
{
    for (int destination = 0; destination < 2; ++destination) {
        if (!run_queued_move_case(0, destination) ||
            !run_queued_move_case(1, destination)) return 1;
    }
    return run_queued_move_with_full_c15_pool() ? 0 : 1;
}
