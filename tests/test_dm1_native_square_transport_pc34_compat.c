/* Native C08/C09 consumers: authentic source-shaped synthetic records.
 * TIMELINE.C F0250/F0251 -> F0249 moves party, then C04, then C05..C15;
 * F0249:1420-1432 repairs the allocated C14 EVENT in place, not via AddEvent.
 */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_v1_f0267_group_physical_pc34_compat.h"
#include "dm1_v1_c15_layout_pc34_compat.h"
#include "dm1_v1_c25_owner_receipt_pc34_compat.h"
#include "memory_sensor_execution_pc34_compat.h"
#include "memory_door_action_pc34_compat.h"
#include "dm1_pc34_door_square_native_timeline.h"
static ResidentTpFixture f;
static struct TickResult_Compat result;

static DM1RuntimeContext_Compat transport_context(void)
{
    DM1RuntimeContext_Compat c;
    memset(&c, 0, sizeof(c));
    c.projectileSourceProfileBound = 1;
    c.projectileSourceProfile = DM1_F0216_SOURCE_PC34;
    return c;
}
static int native_fixture(void)
{
    RT_CHECK(rt_init(&f, 0));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline, 100, 12));
    RT_CHECK(f.tp.scope == 3 && f.tp.targetMapIndex == 0 &&
             f.tp.targetMapX == 1 && f.tp.targetMapY == 0 &&
             f.tp.rotation == 1 && !f.tp.absoluteRotation);
    RT_CHECK(rt_group_owners(&f, 0, 1, 1) == 1 && rt_ai_owners(&f) == 1);
    return 1;
}
/* Admit the loaded C04 through the real startup producers. The legacy
 * resident fixture's manually seeded ACTIVE slot is not a physical owner. */
static int native_admit_cold_group(void)
{
    RT_CHECK(F0859_LIFECYCLE_Init_Compat(&f.world.lifecycle, &f.world.party));
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline, 100, 32));
    memset(&result, 0, sizeof(result));
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world, &result) == 1);
    RT_CHECK(rt_ai_owners(&f) == 1 && f.world.pc34ActiveGroupSourceSlotValid[0] == 1 &&
             f.world.pc34ActiveGroupSourceSlot[0] >= 0 &&
             f.world.pc34ActiveGroupSourceSlot[0] < DM1_PC34_ACTIVE_GROUP_CAPACITY &&
             f.rawGroups[5] == f.world.pc34ActiveGroupSourceSlot[0] &&
             f.world.creatureAI[0].groupCells == f.groups[0].cells);
    return 1;
}
static int queue_open_square(int type)
{
    struct TimelineEvent_Compat e;
    memset(&e, 0, sizeof(e));
    e.kind = TIMELINE_EVENT_SQUARE_STATE; e.fireAtTick = 100;
    e.mapX = e.mapY = 1; e.aux0 = type; e.aux1 = DM1_EFFECT_SET; e.aux4 = 1;
    return F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world, &e);
}
static int dispatch_transport(void)
{
    DM1RuntimeContext_Compat c = transport_context();
    memset(&result, 0, sizeof(result));
    return F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world, &result, &c);
}
static int projectile_on_square(int map, int x, int y, int cell)
{
    unsigned short t = F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon, &f.things, map, x, y);
    int count = 0, guard = 0;
    while (t != THING_NONE && t != THING_ENDOFLIST && guard++ < 32) {
        if (THING_GET_TYPE(t) == THING_TYPE_PROJECTILE && THING_GET_INDEX(t) == 0) {
            RT_CHECK(THING_GET_CELL(t) == cell); ++count;
        }
        t = F0512_DUNGEON_GetThingNext_Compat(&f.things, t);
    }
    RT_CHECK(guard < 32);
    return count;
}
static int create_sparse_c48(void)
{
    struct ProjectileCreateInput_Compat in;
    struct DM1_Event_V1 raw;
    struct TimelineEvent_Compat host;
    int physical = -1;
    for (int filler = 0; filler < 7; ++filler)
        RT_CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&f.world, 0));
    memset(&in, 0, sizeof(in)); csb_v1_projectile_speed_normalization_set(0);
    in.category = PROJECTILE_CATEGORY_MAGICAL; in.subtype = PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
    in.associatedThing = 0xff83; in.ownerKind = PROJECTILE_OWNER_CHAMPION;
    in.ownerIndex = 0; in.mapX = in.mapY = 1; in.direction = 0; in.cell = 0;
    in.firstMoveGraceFlag = 1; in.kineticEnergy = 80; in.attack = 40;
    in.stepEnergy = 10; in.currentTick = 100;
    RT_CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world, &in, &physical) && physical == 0);
    RT_CHECK(f.c14.eventIndex == 7 && rt_read(f.rawC14 + 6) == 7);
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline, 7, &raw, &host));
    /* Preserve the actual F0212 owner; only postpone its next flight so the
     * actual C08 consumer reaches the pending C14 before F0219 does. */
    raw.map_time = DM1_MAP_TIME_MAKE(0, 200); host.fireAtTick = 200;
    RT_CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(&f.world.timeline, 7, &raw, &host, 1));
    f.world.projectiles.entries[0].scheduledAtTick = 200;
    for (int filler = 0; filler < 7; ++filler)
        RT_CHECK(F0734_TIMELINE_NativeRemove_Compat(&f.world.timeline, filler, NULL, NULL));
    RT_CHECK(f.world.timeline.count == 1 && f.c14.eventIndex > f.world.timeline.count &&
             raw.type == DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS &&
             f.world.projectiles.entries[0].firstMoveGraceFlag == 1 &&
             F0890g_ORCH_ValidateF0218ImpactOwner_Compat(&f.world, 0) &&
             projectile_on_square(0, 1, 1, 0) == 1);
    return 1;
}
static int test_actual_c08_group_then_sparse_pending_c14(void)
{
    struct DM1_Event_V1 before, after;
    struct TimelineEvent_Compat hostBefore, hostAfter;
    struct RngState_Compat rng;
    struct ProjectileInstance_Compat liveBefore;
    unsigned motion;
    RT_CHECK(native_fixture() && create_sparse_c48());
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline, 7, &before, &hostBefore));
    liveBefore = f.world.projectiles.entries[0]; rng = f.world.masterRng;
    RT_CHECK(queue_open_square(DM1_EVENT_TELEPORTER));
    RT_CHECK(dispatch_transport() == 1);
    /* C48 whole-square grace lets the real F0266 group move skip the
     * pending projectile. F0249 then transports that C14 independently. */
    RT_CHECK((f.squares[0][4] & 8) && rt_group_owners(&f, 0, 1, 1) == 0 &&
             rt_group_owners(&f, 0, 1, 0) == 1 && rt_ai_owners(&f) == 1 &&
             f.groups[0].health[0] == 100 && rt_read(f.rawGroups + 6) == 100);
    RT_CHECK(projectile_on_square(0, 1, 1, 0) == 0 && projectile_on_square(0, 1, 0, 1) == 1);
    RT_CHECK(f.c14.eventIndex == 7 && rt_read(f.rawC14 + 6) == 7 &&
             f.c14.kineticEnergy == 80 && f.c14.attack == 40 &&
             f.world.projectiles.entries[0].reserved3 &&
             f.world.projectiles.entries[0].mapIndex == 0 &&
             f.world.projectiles.entries[0].mapX == 1 && f.world.projectiles.entries[0].mapY == 0 &&
             f.world.projectiles.entries[0].cell == 1 && f.world.projectiles.entries[0].direction == 1 &&
             f.world.projectiles.entries[0].firstMoveGraceFlag == 1 &&
             f.world.projectiles.entries[0].scheduledAtTick == 200 &&
             f.world.projectiles.entries[0].stepEnergy == liveBefore.stepEnergy);
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline, 7, &after, &hostAfter));
    motion = 1u | (0u << 5) | (1u << 10) | ((unsigned)liveBefore.stepEnergy << 12);
    RT_CHECK(after.map_time == before.map_time && after.type == before.type &&
             after.priority == before.priority && after.b_mapX == 0 &&
             after.b_mapY == (unsigned char)(((THING_TYPE_PROJECTILE << 10) | (1u << 14)) >> 8) &&
             after.c_cell == (unsigned char)motion && after.c_effect == (unsigned char)(motion >> 8) &&
             hostAfter.fireAtTick == hostBefore.fireAtTick && hostAfter.aux2 == hostBefore.aux2 &&
             hostAfter.aux4 == hostBefore.aux4 && hostAfter.mapX == 1 && hostAfter.mapY == 0 &&
             hostAfter.cell == 1 && F0890g_ORCH_ValidateF0218ImpactOwner_Compat(&f.world, 0));
    RT_CHECK(!f.world.pc34NativeTimelineFault && !memcmp(&rng, &f.world.masterRng, sizeof(rng)));
    return 1;
}
static int test_actual_c08_group_without_projectile(void)
{
    RT_CHECK(native_fixture() && queue_open_square(DM1_EVENT_TELEPORTER));
    RT_CHECK(dispatch_transport() == 1 && (f.squares[0][4] & 8) &&
             rt_group_owners(&f, 0, 1, 1) == 0 && rt_group_owners(&f, 0, 1, 0) == 1 &&
             rt_ai_owners(&f) == 1 && f.groups[0].health[0] == 100 &&
             rt_read(f.rawGroups + 6) == 100 && !f.world.pc34NativeTimelineFault);
    RT_CHECK(f.c14.next == THING_NONE && rt_read(f.rawC14) == THING_NONE);
    return 1;
}
static int test_actual_c08_party_without_projectile(void)
{
    DM1_F0267GroupPhysicalRequestPc34 move;
    int sourceReturn = -1;
    RT_CHECK(native_fixture() && native_admit_cold_group());
    /* Keep a genuine loaded group, but move it away through its real owner
     * so party transport does not turn this into a blocked C60 fixture. */
    memset(&move, 0, sizeof(move));
    move.groupThing = THING_TYPE_GROUP << 10;
    move.sourceMapX = move.sourceMapY = 1;
    move.destinationMapX = move.destinationMapY = 0;
    memset(&result, 0, sizeof(result));
    RT_CHECK(F0267_DM1_GROUP_MovePhysicalWithContext_Compat(
        &f.world, &move, &result, NULL, &sourceReturn) && sourceReturn == 0 &&
        rt_group_owners(&f, 0, 0, 0) == 1);
    f.world.party.mapX = f.world.party.mapY = 1; f.world.party.direction = 0;
    RT_CHECK(queue_open_square(DM1_EVENT_TELEPORTER) && dispatch_transport() == 1);
    RT_CHECK(f.world.party.mapIndex == 0 && f.world.partyMapIndex == 0 &&
             f.world.party.mapX == 1 && f.world.party.mapY == 0 && f.world.party.direction == 1 &&
             rt_group_owners(&f, 0, 0, 0) == 1 && f.world.party.champions[0].hp.current == 100 &&
             !f.world.pc34NativeTimelineFault);
    return 1;
}
static int test_actual_c09_finite_group_fall(void)
{
    struct DM1CreatureInfo_Compat info;
    RT_CHECK(native_fixture());
    /* Two finite 3x3 maps on consecutive levels, equal source offsets.
     * Remove the C01 teleporter through F0164 before making the source
     * square a closed pit. Trolin does not levitate and survives one fall. */
    RT_CHECK(F0515_DUNGEON_UnlinkThingFromList_Compat(&f.dungeon, &f.things,
        THING_TYPE_TELEPORTER << 10, THING_ENDOFLIST, 0, 1, 1));
    f.maps[0].level = 0; f.maps[1].level = 1;
    f.groups[0].creatureType = CREATURE_TYPE_TROLIN;
    f.world.creatureAI[0].creatureType = CREATURE_TYPE_TROLIN;
    f.maps[0].allowedCreatureTypes[0] = f.maps[1].allowedCreatureTypes[0] = CREATURE_TYPE_TROLIN;
    rt_group_raw(&f, 0);
    f.squares[0][4] = (DUNGEON_ELEMENT_PIT << 5) | DUNGEON_SQUARE_MASK_THING_LIST;
    RT_CHECK(F0890d_ORCH_GetCreatureInfoForWorld_Compat(&f.world, CREATURE_TYPE_TROLIN, &info) &&
             !(info.attributes & CREATURE_ATTR_MASK_LEVITATION) && rt_group_owners(&f, 0, 1, 1) == 1);
    RT_CHECK(queue_open_square(DM1_EVENT_PIT) && dispatch_transport() == 1);
    RT_CHECK((f.squares[0][4] & 8) && rt_group_owners(&f, 0, 1, 1) == 0 &&
             rt_group_owners(&f, 1, 1, 1) == 1 &&
             f.groups[0].health[0] > 0 && f.groups[0].health[0] < 100 &&
             rt_read(f.rawGroups + 6) == f.groups[0].health[0] &&
             !f.world.pc34NativeTimelineFault);
    return 1;
}
static int test_moved_c24_proof(int physical,
    const struct DM1_Event_V1 *source, const struct TimelineEvent_Compat *event,
    const struct ExplosionInstance_Compat *live);
static int test_full_queue_c15_destination_sensor_failure(void);
static int test_actual_sparse_c25_transport(void);
static int test_actual_c08_large_floor_pile(void);
static int test_actual_c08_late_cycle_reject(void);
static int test_source_c24_intentionally_not_relocated(void);
int main(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "large-floor-pile"))
        return test_actual_c08_large_floor_pile() ? 0 : 1;
    if (argc == 2 && !strcmp(argv[1], "late-cycle"))
        return test_actual_c08_late_cycle_reject() ? 0 : 1;
    if (argc != 1) {
        fprintf(stderr, "usage: %s [large-floor-pile|late-cycle]\n", argv[0]);
        return 2;
    }
    /* Run the independent source square paths before the intentionally
     * strict pending-C14 regression, so RED does not hide their evidence. */
    if (!test_actual_c08_large_floor_pile() ||
        !test_actual_c08_late_cycle_reject() ||
        !test_full_queue_c15_destination_sensor_failure() ||
        !test_actual_sparse_c25_transport() ||
        !test_source_c24_intentionally_not_relocated() ||
        !test_actual_c08_group_without_projectile() ||
        !test_actual_c08_party_without_projectile() ||
        !test_actual_c09_finite_group_fall() ||
        !test_actual_c08_group_then_sparse_pending_c14()) return 1;
    puts("PASS native C08/C09 source square transport and pending physical C14 owner");
    return 0;
}
static int explosion_on_square(int map, int x, int y, int cell)
{
    unsigned short t = F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon, &f.things, map, x, y);
    int count = 0, guard = 0;
    while (t != THING_NONE && t != THING_ENDOFLIST && guard++ < 32) {
        if (THING_GET_TYPE(t) == THING_TYPE_EXPLOSION && THING_GET_INDEX(t) == 0) {
            RT_CHECK(THING_GET_CELL(t) == cell); ++count;
        }
        t = F0512_DUNGEON_GetThingNext_Compat(&f.things, t);
    }
    RT_CHECK(guard < 32);
    return count;
}
static int test_actual_sparse_c25_transport(void)
{
    struct ExplosionCreateInput_Compat input;
    struct DM1_Event_V1 before, after;
    struct TimelineEvent_Compat hostBefore, hostAfter;
    struct ExplosionInstance_Compat live;
    unsigned short thing;
    unsigned char priority;
    RT_CHECK(native_fixture());
    for (int filler = 0; filler < 7; ++filler)
        RT_CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&f.world, 0));
    memset(&input, 0, sizeof(input));
    input.explosionType = C003_EXPLOSION_HARM_NON_MATERIAL; input.attack = 1;
    input.mapX = input.mapY = 1; input.currentTick = 100;
    input.ownerKind = PROJECTILE_OWNER_CHAMPION; input.creatorProjectileSlot = -1;
    RT_CHECK(F0887_ORCH_CreateSourceExplosion_Compat(&f.world, &input, 0));
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline, 7, &before, &hostBefore) &&
             before.type == DM1_EVENT_EXPLOSION && hostBefore.aux0 == 0 && explosion_on_square(0, 1, 1, 0) == 1);
    before.map_time = DM1_MAP_TIME_MAKE(0, 200); hostBefore.fireAtTick = 200;
    RT_CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(&f.world.timeline, 7, &before, &hostBefore, 1));
    for (int filler = 0; filler < 7; ++filler)
        RT_CHECK(F0734_TIMELINE_NativeRemove_Compat(&f.world.timeline, filler, NULL, NULL));
    live = f.world.explosions.entries[0];
    RT_CHECK(queue_open_square(DM1_EVENT_TELEPORTER) && dispatch_transport() == 1);
    RT_CHECK(rt_group_owners(&f, 0, 1, 0) == 1 && explosion_on_square(0, 1, 1, 0) == 0 &&
             explosion_on_square(0, 1, 0, 1) == 1 &&
             F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline, 7, &after, &hostAfter));
    thing = (THING_TYPE_EXPLOSION << 10) | (1u << 14);
    RT_CHECK(after.map_time == before.map_time && after.type == before.type &&
             after.priority == before.priority && after.b_mapX == 1 && after.b_mapY == 0 &&
             after.c_cell == (unsigned char)thing && after.c_effect == (unsigned char)(thing >> 8) &&
             hostAfter.fireAtTick == hostBefore.fireAtTick && hostAfter.aux0 == hostBefore.aux0 &&
             hostAfter.aux1 == hostBefore.aux1 && hostAfter.aux2 == hostBefore.aux2 &&
             hostAfter.mapX == 1 && hostAfter.mapY == 0 && hostAfter.cell == 1 &&
             dm1_v1_c25_owner_receipt_unpack_pc34(hostAfter.aux4, &thing, &priority) &&
             thing == ((THING_TYPE_EXPLOSION << 10) | (1u << 14)) && priority == before.priority);
    RT_CHECK(f.world.explosions.entries[0].mapX == 1 && f.world.explosions.entries[0].mapY == 0 &&
             f.world.explosions.entries[0].cell == 1 && f.world.explosions.entries[0].attack == live.attack &&
             f.world.explosions.entries[0].explosionType == live.explosionType &&
             rt_read(f.rawC15) == f.c15.next && f.rawC15[2] == (f.c15.type | (f.c15.centered << 7)) &&
             f.rawC15[3] == f.c15.attack && !f.world.pc34NativeTimelineFault);
    return 1;
}
static int test_source_c24_intentionally_not_relocated(void)
{
    DM1_C15PoolReservationPc34 reservation;
    struct ExplosionCreateInput_Compat input;
    struct TimelineEvent_Compat unusedFirst, event, hostAfter;
    struct DM1_Event_V1 source, sourceAfter;
    struct ExplosionInstance_Compat liveBefore;
    int liveSlot = -1, physical = -1;
    uint32_t fingerprint;
    RT_CHECK(native_fixture());
    /* Production F0166/F0163 constructors and F0821, in the same order as
     * M11's private m11_spawn_fluxcage_f0224. C24 producer integration itself
     * remains separate: publish the exact source F0224 EVENT through F0238. */
    RT_CHECK(dm1_v1_c15_pool_reserve_pc34(&f.things, &reservation) &&
             dm1_v1_c15_pool_initialize_and_link_pc34(&reservation, &f.dungeon,
                C050_EXPLOSION_FLUXCAGE, 0, 0, 0, 0, 1, 1));
    memset(&input, 0, sizeof(input)); input.explosionType = C050_EXPLOSION_FLUXCAGE;
    input.mapX = input.mapY = 1; input.currentTick = 100;
    input.ownerKind = PROJECTILE_OWNER_CHAMPION; input.creatorProjectileSlot = -1;
    RT_CHECK(F0821_EXPLOSION_Create_Compat(&input, &f.world.explosions, &liveSlot, &unusedFirst) && liveSlot == 0);
    fingerprint = dm1_v1_c24_fluxcage_owner_fingerprint_pc34(f.rawC15, 4);
    RT_CHECK(fingerprint != 0);
    f.world.explosions.entries[0].sourceC15Fingerprint = fingerprint;
    f.world.explosions.entries[0].sourceC25Priority = 0;
    memset(&event, 0, sizeof(event)); event.kind = TIMELINE_EVENT_REMOVE_FLUXCAGE;
    event.fireAtTick = 200; event.mapX = event.mapY = 1;
    event.aux0 = liveSlot; event.aux1 = C050_EXPLOSION_FLUXCAGE;
    event.aux2 = reservation.thing; event.aux3 = (int)fingerprint;
    memset(&source, 0, sizeof(source)); source.type = DM1_EVENT_REMOVE_FLUXCAGE;
    source.map_time = DM1_MAP_TIME_MAKE(0, 200); source.b_mapX = source.b_mapY = 1;
    source.c_cell = (unsigned char)reservation.thing; source.c_effect = (unsigned char)(reservation.thing >> 8);
    RT_CHECK(F0733_TIMELINE_NativeSchedule_Compat(&f.world.timeline, &source, &event, &physical));
    liveBefore = f.world.explosions.entries[0];
    RT_CHECK(queue_open_square(DM1_EVENT_TELEPORTER) && dispatch_transport() == 1);
    RT_CHECK(explosion_on_square(0, 1, 1, 0) == 0 && explosion_on_square(0, 1, 0, 1) == 1 &&
             F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline, physical, &sourceAfter, &hostAfter));
    /* TIMELINE.C F0249:1434-1452 only repairs C25. C24 deliberately keeps
     * stale source coordinates/C.Slot and its associated runtime receipt. */
    RT_CHECK(!memcmp(&source, &sourceAfter, sizeof(source)) &&
             !memcmp(&event, &hostAfter, sizeof(event)) &&
             !memcmp(&liveBefore, &f.world.explosions.entries[0], sizeof(liveBefore)) &&
             !f.world.pc34NativeTimelineFault);
    {
        struct ProjectileCreateInput_Compat projectile;
        struct F0267ThingMoveRequestPc34Compat move;
        struct F0267ThingMoveResultPc34Compat moved;
        int owner = -1;
        memset(&projectile, 0, sizeof(projectile));
        projectile.category = PROJECTILE_CATEGORY_MAGICAL;
        projectile.subtype = PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
        projectile.associatedThing = 0xff83; projectile.ownerKind = PROJECTILE_OWNER_CHAMPION;
        projectile.mapX = projectile.mapY = 1; projectile.direction = 0;
        projectile.kineticEnergy = 80; projectile.attack = 40;
        projectile.stepEnergy = 10; projectile.firstMoveGraceFlag = 1; projectile.currentTick = 100;
        RT_CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world, &projectile, &owner) && owner == 0);
        memset(&move, 0, sizeof(move)); memset(&moved, 0, sizeof(moved));
        move.thing = THING_TYPE_PROJECTILE << 10;
        move.sourceMapX = move.sourceMapY = move.destinationMapX = move.destinationMapY = 1;
        /* A later genuine move must not reject the already moved C24's
         * deliberately stale source receipt as an unrelated corrupt owner. */
        RT_CHECK(F0267_MOVE_MoveThingOnLoadedChain_Compat(&f.world, &move, &moved) && moved.moved &&
                 moved.finalMapX == 1 && moved.finalMapY == 0 &&
                 projectile_on_square(0, 1, 0, 1) == 1 &&
                 F0890g_ORCH_ValidateF0218ImpactOwner_Compat(&f.world, 0));
        RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline, physical, &sourceAfter, &hostAfter) &&
                 !memcmp(&source, &sourceAfter, sizeof(source)) &&
                 !memcmp(&event, &hostAfter, sizeof(event)) &&
                 !memcmp(&liveBefore, &f.world.explosions.entries[0], sizeof(liveBefore)) &&
                 !f.world.pc34NativeTimelineFault);
    }
    RT_CHECK(test_moved_c24_proof(physical, &source, &event, &liveBefore));
    return 1;
}
static int test_full_queue_c15_destination_sensor_failure(void)
{
    static struct DungeonSensor_Compat sensor;
    static unsigned char rawSensor[8];
    struct ExplosionCreateInput_Compat input;
    struct F0267ThingMoveRequestPc34Compat request;
    struct F0267ThingMoveResultPc34Compat moved;
    struct SensorTriggerResultList_Compat triggers;
    struct TimelineQueue_Compat beforeQueue;
    struct ExplosionInstance_Compat beforeLive;
    RT_CHECK(native_fixture());
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline, 100, 4));
    memset(&input, 0, sizeof(input));
    input.explosionType = C003_EXPLOSION_HARM_NON_MATERIAL; input.attack = 1;
    input.currentTick = 100; input.ownerKind = PROJECTILE_OWNER_CHAMPION;
    input.creatorProjectileSlot = -1;
    RT_CHECK(F0887_ORCH_CreateSourceExplosion_Compat(&f.world, &input, 0));
    for (int filler = 0; filler < 3; ++filler)
        RT_CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&f.world, 0));
    RT_CHECK(f.world.timeline.count == f.world.timeline.capacity);
    /* Actual C001 floor weight sensor: an entering C15 reaches F0276 even
     * when levitating (source BUG0_29), then F0272/F0268 requests C07 SET. */
    memset(&sensor, 0, sizeof(sensor)); memset(rawSensor, 0, sizeof(rawSensor));
    sensor.next = THING_ENDOFLIST;
    sensor.sensorType = DM1_SENSOR_FLOOR_THERON_PARTY_CREATURE_OBJECT;
    sensor.onceOnly = 1; sensor.effect = DM1_EFFECT_SET;
    sensor.targetMapX = 0; sensor.targetMapY = 2;
    rt_word(rawSensor, THING_ENDOFLIST); rt_word(rawSensor + 2, sensor.sensorType);
    rt_word(rawSensor + 4, 1u << 2); rt_word(rawSensor + 6, 2u << 11);
    f.things.sensors = &sensor;
    f.things.sensorCount = f.things.thingCounts[THING_TYPE_SENSOR] =
        f.dungeon.header.thingCounts[THING_TYPE_SENSOR] = 1;
    f.things.rawThingData[THING_TYPE_SENSOR] = rawSensor;
    f.squares[0][1] = DUNGEON_ELEMENT_CORRIDOR << 5;
    f.squares[0][2] = DUNGEON_ELEMENT_FAKEWALL << 5;
    RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon, &f.things,
        THING_TYPE_SENSOR << 10, THING_ENDOFLIST, 0, 0, 1));
    memset(&triggers, 0, sizeof(triggers));
    RT_CHECK(F0276_SENSOR_EvaluateExplosionChangeWithParty_Compat(&f.dungeon,
        &f.things, 0, 0, 1, THING_TYPE_EXPLOSION << 10, 1, 0, &triggers) &&
        triggers.count == 1 && triggers.results[0].triggered &&
        triggers.results[0].resolvedEffect == DM1_EFFECT_SET &&
        triggers.results[0].targetMapX == 0 && triggers.results[0].targetMapY == 2);
    memset(&request, 0, sizeof(request)); memset(&moved, 0, sizeof(moved));
    request.thing = THING_TYPE_EXPLOSION << 10;
    request.destinationMapY = 1;
    beforeQueue = f.world.timeline; beforeLive = f.world.explosions.entries[0];
    RT_CHECK(!F0267_MOVE_MoveThingOnLoadedChain_Compat(&f.world, &request, &moved));
    /* Source departure / OnceOnly changes may already have occurred. A
     * failed mandatory EVENT must stop before destination link and tails. */
    RT_CHECK(f.world.pc34NativeTimelineFault && moved.sensorDispatchOverflow &&
             !moved.destinationLinked && !moved.moved &&
             explosion_on_square(0, 0, 1, 0) == 0 &&
             !memcmp(&beforeQueue, &f.world.timeline, sizeof(beforeQueue)) &&
             !memcmp(&beforeLive, &f.world.explosions.entries[0], sizeof(beforeLive)) &&
             f.squares[0][2] == (DUNGEON_ELEMENT_FAKEWALL << 5));
    return 1;
}
static int test_moved_c24_proof(int physical,
    const struct DM1_Event_V1 *source, const struct TimelineEvent_Compat *event,
    const struct ExplosionInstance_Compat *live)
{
    static struct GameWorld_Compat saved, cloned;
    struct DungeonExplosion_Compat c15Saved;
    unsigned char rawC15Saved[4];
    static unsigned char wire[262144];
    static ResidentTpFixture beforeDue;
    struct F0267ThingMoveRequestPc34Compat request;
    struct F0267ThingMoveResultPc34Compat moved;
    struct DM1_Event_V1 raw;
    struct TimelineEvent_Compat host, preview;
    struct RngState_Compat rng;
    uint32_t hash, repeatHash, changedHash;
    int written = -1;
    RT_CHECK(f.world.pc34MovedFluxcages[0].active &&
             f.world.pc34MovedFluxcages[0].physicalSlot == physical &&
             f.world.pc34MovedFluxcages[0].floorThing == ((THING_TYPE_EXPLOSION << 10) | (1u << 14)) &&
             f.world.pc34MovedFluxcages[0].floorMapIndex == 0 &&
             f.world.pc34MovedFluxcages[0].floorMapX == 1 &&
             f.world.pc34MovedFluxcages[0].floorMapY == 0 &&
             f.world.pc34MovedFluxcages[0].transportCount == 1);
    memset(&request, 0, sizeof(request)); memset(&moved, 0, sizeof(moved));
    request.thing = (THING_TYPE_EXPLOSION << 10) | (1u << 14);
    request.sourceMapX = 1; request.sourceMapY = 0;
    request.destinationMapX = request.destinationMapY = 1;
    RT_CHECK(F0267_MOVE_MoveThingOnLoadedChain_Compat(&f.world, &request, &moved) && moved.moved &&
             explosion_on_square(0, 1, 0, 2) == 1 &&
             f.world.pc34MovedFluxcages[0].transportCount == 2 &&
             f.world.pc34MovedFluxcages[0].floorThing == ((THING_TYPE_EXPLOSION << 10) | (2u << 14)) &&
             f.world.pc34MovedFluxcages[0].physicalSlot == physical &&
             f.world.pc34MovedFluxcages[0].firstTransportTick == 100 &&
             f.world.pc34MovedFluxcages[0].lastTransportTick == 100);
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline, physical, &raw, &host) &&
             !memcmp(source, &raw, sizeof(raw)) && !memcmp(event, &host, sizeof(host)) &&
             !memcmp(live, &f.world.explosions.entries[0], sizeof(*live)));
    RT_CHECK(F0891_ORCH_WorldHash_Compat(&f.world, &hash) && hash != 0 &&
             F0891_ORCH_WorldHash_Compat(&f.world, &repeatHash) && repeatHash == hash);
    /* F0880b is deliberately a structural clone: the clone borrows the
     * dungeon/Things and F0883 frees them only when ownsDungeon is set. */
    RT_CHECK(F0880b_WORLD_Clone_Compat(&f.world, &cloned) && !cloned.ownsDungeon &&
             cloned.dungeon == f.world.dungeon && cloned.things == f.world.things &&
             !memcmp(cloned.pc34MovedFluxcages, f.world.pc34MovedFluxcages,
                     sizeof(cloned.pc34MovedFluxcages)) &&
             F0891_ORCH_WorldHash_Compat(&cloned, &changedHash) && changedHash == hash);
    F0883_WORLD_Free_Compat(&cloned);
    RT_CHECK(!cloned.dungeon && !cloned.things &&
             f.world.pc34MovedFluxcages[0].active &&
             F0891_ORCH_WorldHash_Compat(&f.world, &changedHash) && changedHash == hash);
    saved = f.world;
    c15Saved = f.c15; memcpy(rawC15Saved, f.rawC15, sizeof(rawC15Saved));
    ++f.world.pc34MovedFluxcages[0].transportCount;
    RT_CHECK(F0891_ORCH_WorldHash_Compat(&f.world, &changedHash) && changedHash != hash);
    f.world = saved;
    memset(&preview, 0, sizeof(preview)); preview.kind = TIMELINE_EVENT_SQUARE_STATE;
    preview.fireAtTick = 101; preview.mapX = 0; preview.mapY = 2;
    preview.aux0 = DM1_EVENT_FAKEWALL; preview.aux1 = DM1_EFFECT_SET;
    for (int forgery = 0; forgery < 11; ++forgery) {
        f.world = saved;
        if (forgery == 0) f.world.pc34MovedFluxcages[0].active = 0;
        if (forgery == 1) f.world.pc34MovedFluxcages[0].physicalSlot = (physical + 1) % f.world.timeline.capacity;
        if (forgery == 2) f.world.pc34MovedFluxcages[0].floorThing ^= 1;
        if (forgery == 3) f.world.pc34MovedFluxcages[0].sourceEvent.b_mapY ^= 1;
        if (forgery == 4) f.world.pc34MovedFluxcages[0].eventPayload.aux2 ^= 1;
        if (forgery == 5) f.world.pc34MovedFluxcages[0].frozenLive.slotIndex ^= 1;
        if (forgery == 6) f.world.pc34MovedFluxcages[0].floorMapY = 2;
        if (forgery == 7) memset(f.world.pc34MovedFluxcages, 0, sizeof(f.world.pc34MovedFluxcages));
        if (forgery == 8 || forgery == 9) {
            RT_CHECK(F0734_TIMELINE_NativeRemove_Compat(&f.world.timeline, physical, NULL, NULL));
            if (forgery == 9) {
                struct TimelineEvent_Compat replacement;
                struct DM1_Event_V1 replacementSource;
                int replacedPhysical = -1;
                RT_CHECK(F0713_DOOR_BuildAnimationEvent_Compat(0, 0, 2,
                    DM1_EFFECT_SET, 400, &replacement) &&
                    DM1_PC34_DoorSquare_PackNew(&replacement, &replacementSource) &&
                    F0733_TIMELINE_NativeSchedule_Compat(&f.world.timeline,
                        &replacementSource, &replacement, &replacedPhysical) && replacedPhysical == physical);
            }
        }
        if (forgery == 10) {
            /* Intentional C15 pool-row reuse corruption: the same index
             * and floor chain no longer hold the original C050 identity. */
            f.c15.type = C003_EXPLOSION_HARM_NON_MATERIAL; f.c15.attack = 1;
            f.rawC15[2] = C003_EXPLOSION_HARM_NON_MATERIAL; f.rawC15[3] = 1;
        }
        RT_CHECK(!F0891_ORCH_WorldHash_Compat(&f.world, &changedHash) &&
                 !F0890k_ORCH_PreviewNativeDoorSquareSchedule_Compat(&f.world, &preview));
        f.c15 = c15Saved; memcpy(f.rawC15, rawC15Saved, sizeof(rawC15Saved));
    }
    f.world = saved;
    RT_CHECK(!F0897_WORLD_Serialize_Compat(&f.world, wire, (int)sizeof(wire), &written));
    /* F0267's genuine group TP also creates F0180 C37. Fixture-only clock
     * isolation postpones ALL other actual owners, retaining physical slots,
     * source unions and projections, rather than expecting F0261 to ignore
     * legitimate earlier group events. No source C24 expiry is claimed. */
    {
        int head;
        RT_CHECK(F0735_TIMELINE_NativePeek_Compat(&f.world.timeline, &head, &raw, &host));
        fprintf(stderr, "C24_DUE pre-isolation head%d type%d time%u count%d C24slot%d\n",
            head, raw.type, DM1_MAP_TIME_TIME(raw.map_time), f.world.timeline.count, physical);
        for (int slot = 0; slot < f.world.timeline.capacity; ++slot) {
            if (slot == physical || !F0731_TIMELINE_NativeSlotLookup_Compat(
                    &f.world.timeline, slot, &raw, &host)) continue;
            fprintf(stderr, "C24_DUE postpone slot%d type%d time%u->300\n",
                slot, raw.type, DM1_MAP_TIME_TIME(raw.map_time));
            raw.map_time = DM1_MAP_TIME_MAKE(DM1_MAP_TIME_MAP(raw.map_time), 300);
            host.fireAtTick = 300;
            RT_CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(&f.world.timeline, slot, &raw, &host, 1));
            if (host.kind == TIMELINE_EVENT_PROJECTILE_MOVE)
                f.world.projectiles.entries[host.aux0].scheduledAtTick = 300;
        }
        RT_CHECK(F0735_TIMELINE_NativePeek_Compat(&f.world.timeline, &head, &raw, &host) &&
                 head == physical && raw.type == DM1_EVENT_REMOVE_FLUXCAGE &&
                 DM1_MAP_TIME_TIME(raw.map_time) == 200 && host.fireAtTick == 200);
    }
    RT_CHECK(F0724_TIMELINE_Tick_Compat(&f.world.timeline, 100)); f.world.gameTick = 200;
    f.world.pc34M10ProjectileDispatchTick = 200; f.world.pc34M10ProjectileDispatchMask = 0;
    {
        int head;
        RT_CHECK(F0735_TIMELINE_NativePeek_Compat(&f.world.timeline, &head, &raw, &host) &&
                 head == physical && raw.type == DM1_EVENT_REMOVE_FLUXCAGE &&
                 DM1_MAP_TIME_TIME(raw.map_time) == 200 && host.fireAtTick == 200);
    }
    beforeDue = f; rng = f.world.masterRng;
    {
        int rc = dispatch_transport();
        /* F0261 searches the original square. The moved cage is absent
         * there, so F0164 leaves both floor heads untouched. F0261 still
         * clears the C15 link and frees the explosion, leaving the source
         * dangling reference at its destination. */
        RT_CHECK(rc == 1 && !f.world.pc34NativeTimelineFault &&
                 f.world.timeline.count == beforeDue.world.timeline.count - 1 &&
                 !memcmp(&rng, &f.world.masterRng, sizeof(rng)) &&
                 !memcmp(beforeDue.squares, f.squares, sizeof(f.squares)) &&
                 !memcmp(beforeDue.heads, f.heads, sizeof(f.heads)) &&
                 f.c15.next == THING_NONE && rt_read(f.rawC15) == THING_NONE &&
                 !f.world.explosions.entries[event->aux0].reserved0 &&
                 !f.world.pc34MovedFluxcages[event->aux0].active &&
                 !F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline, physical, &raw, &host));
    }
    return 1;
}
static int large_pile_group_owners(int map, int x, int y)
{
    unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon, &f.things, map, x, y);
    int count = 0, steps = 0;
    while (thing != THING_NONE && thing != THING_ENDOFLIST && steps++ < (1 << 14)) {
        if (THING_GET_TYPE(thing) == THING_TYPE_GROUP && THING_GET_INDEX(thing) == 0) ++count;
        thing = F0512_DUNGEON_GetThingNext_Compat(&f.things, thing);
    }
    return steps < (1 << 14) ? count : -1;
}
static int test_actual_c08_large_floor_pile(void)
{
    enum { PILE_COUNT = 70, SOURCE_BARE_IDENTITIES = 1 << 14 };
    static struct DungeonJunk_Compat junk[PILE_COUNT];
    static unsigned char rawJunk[PILE_COUNT * 4];
    int owners[PILE_COUNT];
    struct RngState_Compat rng;
    RT_CHECK(rt_init(&f, 0));
    memset(junk, 0, sizeof(junk)); memset(rawJunk, 0, sizeof(rawJunk));
    memset(owners, 0, sizeof(owners));
    f.things.junks = junk; f.things.junkCount = PILE_COUNT;
    f.things.thingCounts[THING_TYPE_JUNK] = f.dungeon.header.thingCounts[THING_TYPE_JUNK] = PILE_COUNT;
    f.things.rawThingData[THING_TYPE_JUNK] = rawJunk;
    for (int i = 0; i < PILE_COUNT; ++i) {
        unsigned short thing = (THING_TYPE_JUNK << 10) | i | ((unsigned)(i & 3) << 14);
        junk[i].next = THING_ENDOFLIST; junk[i].type = 0;
        junk[i].chargeCount = (unsigned char)(i & 3);
        rt_word(rawJunk + i * 4, THING_ENDOFLIST);
        rt_word(rawJunk + i * 4 + 2, (unsigned)(i & 3) << 14);
        /* F0163 production linkage maintains raw/typed Next and the compact
         * SFT/column bases; the fixture never installs a fabricated chain. */
        RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon, &f.things,
            thing, THING_ENDOFLIST, 0, 1, 1));
    }
    RT_CHECK(large_pile_group_owners(0, 1, 1) == 1);
    for (int i = 0; i < PILE_COUNT; ++i)
        RT_CHECK(rt_read(rawJunk + i * 4) == junk[i].next);
    RT_CHECK(native_admit_cold_group());
    rng = f.world.masterRng;
    RT_CHECK(queue_open_square(DM1_EVENT_TELEPORTER));
    {
        int rc = dispatch_transport();
        if (rc != 1 || f.world.pc34NativeTimelineFault)
            fprintf(stderr, "C08_LARGE_PILE rc%d fault%d count%d expectedObjects%d\n",
                rc, f.world.pc34NativeTimelineFault, f.world.timeline.count, PILE_COUNT);
        RT_CHECK(rc == 1 && !f.world.pc34NativeTimelineFault);
    }
    RT_CHECK(large_pile_group_owners(0, 1, 1) == 0 && large_pile_group_owners(0, 1, 0) == 1 &&
             f.groups[0].health[0] == 100 && rt_read(f.rawGroups + 6) == 100 && rt_ai_owners(&f) == 1);
    /* Enumerate every physical floor owner. The 14-bit bare identity, not
     * the 64-entry host diagnostic budget, bounds an intrusive source list. */
    for (int map = 0; map < 2; ++map) for (int x = 0; x < f.maps[map].width; ++x)
        for (int y = 0; y < f.maps[map].height; ++y) {
            unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
                &f.dungeon, &f.things, map, x, y);
            int steps = 0;
            while (thing != THING_NONE && thing != THING_ENDOFLIST && steps++ < SOURCE_BARE_IDENTITIES) {
                int type = THING_GET_TYPE(thing), index = THING_GET_INDEX(thing);
                if (type == THING_TYPE_JUNK) {
                    RT_CHECK(index >= 0 && index < PILE_COUNT && map == 0 && x == 1 && y == 0 &&
                             THING_GET_CELL(thing) == ((index + 1) & 3));
                    ++owners[index];
                }
                thing = F0512_DUNGEON_GetThingNext_Compat(&f.things, thing);
            }
            RT_CHECK(steps < SOURCE_BARE_IDENTITIES && thing == THING_ENDOFLIST);
        }
    for (int i = 0; i < PILE_COUNT; ++i)
        RT_CHECK(owners[i] == 1 && rt_read(rawJunk + i * 4) == junk[i].next &&
                 rt_read(rawJunk + i * 4 + 2) == (unsigned)((i & 3) << 14) &&
                 junk[i].type == 0 && junk[i].chargeCount == (i & 3));
    RT_CHECK(!memcmp(&rng, &f.world.masterRng, sizeof(rng)));
    puts("PASS native C08 large floor pile: group first, 70 source identities and rotated cells");
    return 1;
}
static int test_actual_c08_late_cycle_reject(void)
{
    enum { PILE_COUNT = 70 };
    static struct DungeonJunk_Compat junk[PILE_COUNT], junkBefore[PILE_COUNT];
    static unsigned char rawJunk[PILE_COUNT * 4], rawBefore[PILE_COUNT * 4];
    DM1_F0267GroupPhysicalRequestPc34 move;
    struct RngState_Compat rng;
    unsigned short headsBefore[8], columnsBefore[7];
    int sourceReturn = -1, pendingBefore;
    RT_CHECK(rt_init(&f, 0) && native_admit_cold_group());
    /* Move the real C04 away first. With no source group and no C14, C08
     * reaches F0249's ordinary-Thing snapshot instead of failing in F0266. */
    memset(&move, 0, sizeof(move)); memset(&result, 0, sizeof(result));
    move.groupThing = THING_TYPE_GROUP << 10;
    move.sourceMapX = move.sourceMapY = 1;
    RT_CHECK(F0267_DM1_GROUP_MovePhysicalWithContext_Compat(
        &f.world, &move, &result, NULL, &sourceReturn) && sourceReturn == 0 &&
        rt_group_owners(&f, 0, 0, 0) == 1);
    memset(junk, 0, sizeof(junk)); memset(rawJunk, 0, sizeof(rawJunk));
    f.things.junks = junk; f.things.junkCount = PILE_COUNT;
    f.things.thingCounts[THING_TYPE_JUNK] = f.dungeon.header.thingCounts[THING_TYPE_JUNK] = PILE_COUNT;
    f.things.rawThingData[THING_TYPE_JUNK] = rawJunk;
    for (int i = 0; i < PILE_COUNT; ++i) {
        unsigned short thing = (THING_TYPE_JUNK << 10) | i | ((unsigned)(i & 3) << 14);
        junk[i].next = THING_ENDOFLIST; rt_word(rawJunk + i * 4, THING_ENDOFLIST);
        RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon, &f.things,
            thing, THING_ENDOFLIST, 0, 1, 1));
    }
    /* Admit the real source EVENT while the loaded chain is still valid.
     * Then inject one intentional late raw+typed cycle, not an engine state
     * claimed to occur in original play. It repeats after all 70 identities. */
    RT_CHECK(queue_open_square(DM1_EVENT_TELEPORTER));
    pendingBefore = f.world.timeline.count;
    junk[PILE_COUNT - 1].next = (THING_TYPE_JUNK << 10) | 60;
    rt_word(rawJunk + (PILE_COUNT - 1) * 4, junk[PILE_COUNT - 1].next);
    memcpy(junkBefore, junk, sizeof(junk)); memcpy(rawBefore, rawJunk, sizeof(rawJunk));
    memcpy(headsBefore, f.heads, sizeof(headsBefore));
    memcpy(columnsBefore, f.columns, sizeof(columnsBefore)); rng = f.world.masterRng;
    {
        int rc = dispatch_transport();
        int opened = !!(f.squares[0][4] & 8);
        int objectsUnchanged = !memcmp(junkBefore, junk, sizeof(junk)) &&
            !memcmp(rawBefore, rawJunk, sizeof(rawJunk));
        fprintf(stderr, "C08_CYCLIC_PILE rc%d fault%d sourceOpen%d remainingEvents%d objectsUnchanged%d\n",
            rc, f.world.pc34NativeTimelineFault, opened, f.world.timeline.count, objectsUnchanged);
        /* F0250 has opened the TP and F0239 has freed C08 before the late
         * F0249 cycle is rejected. No repeated object transport may follow;
         * source partial progress is retained rather than asserted away. */
        RT_CHECK(rc == -1 && f.world.pc34NativeTimelineFault && opened &&
                 pendingBefore > 0 && f.world.timeline.count == pendingBefore - 1 &&
                 objectsUnchanged &&
                 !memcmp(headsBefore, f.heads, sizeof(headsBefore)) &&
                 !memcmp(columnsBefore, f.columns, sizeof(columnsBefore)) &&
                 !memcmp(&rng, &f.world.masterRng, sizeof(rng)) &&
                 rt_group_owners(&f, 0, 0, 0) == 1 && f.groups[0].health[0] == 100);
    }
    puts("PASS native C08 rejects late cyclic floor chain before ordinary transport");
    return 1;
}
