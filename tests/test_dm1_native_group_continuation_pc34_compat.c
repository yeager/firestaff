/* Native C37 continuation after actual F0195 bootstrap.
 * GROUP.C F0180:328-338 schedules one C37 without deleting older events;
 * MENU.C F0401:978-984 performs F0182/F0180 before committing FLEE.
 * Constructed source fixtures, not original-media campaign evidence.
 */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_v1_f0267_group_physical_pc34_compat.h"

static ResidentTpFixture f;

typedef struct ProjectileOwnerSnapshot {
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    struct DungeonProjectile_Compat typed;
    struct ProjectileInstance_Compat live;
    unsigned char raw[8];
    int physical;
} ProjectileOwnerSnapshot;

static int source_event_equal(const struct DM1_Event_V1 *a,
                               const struct DM1_Event_V1 *b)
{
    return a->map_time == b->map_time && a->type == b->type &&
           a->priority == b->priority && a->b_mapX == b->b_mapX &&
           a->b_mapY == b->b_mapY && a->c_cell == b->c_cell &&
           a->c_effect == b->c_effect;
}

static int source_c37_at(int physical)
{
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    struct DM1CreatureInfo_Compat info;
    RT_CHECK(F0890d_ORCH_GetCreatureInfoForWorld_Compat(
        &f.world, f.groups[0].creatureType, &info));
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
        &f.world.timeline, physical, &source, &payload));
    RT_CHECK(source.type == DM1_EVENT_UPDATE_BEHAVIOR_GROUP &&
             source.priority == 255 - info.movementTicks &&
             source.map_time == DM1_MAP_TIME_MAKE(0, 101) &&
             source.b_mapX == 1 && source.b_mapY == 1 &&
             source.c_cell == 0 && source.c_effect == 0);
    RT_CHECK(payload.kind == TIMELINE_EVENT_CREATURE_REACTION &&
             payload.fireAtTick == 101 && payload.mapIndex == 0 &&
             payload.mapX == 1 && payload.mapY == 1 && payload.aux0 == 0 &&
             payload.aux1 == f.groups[0].creatureType &&
             payload.aux2 == DM1_EVENT_UPDATE_BEHAVIOR_GROUP && payload.aux3 == 0 &&
             payload.aux4 == (0x100 | TIMELINE_AUX4_SOURCE_PRIORITY_VALID |
                              (255 - info.movementTicks)));
    return 1;
}

static int prepare_native_bootstrap(int capacity)
{
    struct TickResult_Compat result;
    RT_CHECK(rt_init(&f, 0));
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
    RT_CHECK(f.world.creatureAICount == 0);
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline, 100, capacity));
    memset(&result, 0, sizeof(result));
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(
        &f.world, &result) == 1);
    RT_CHECK(f.world.creatureAICount == 1 && f.world.timeline.count == 1 &&
             f.world.timeline.nativePool.firstUnusedIndex == 1 && source_c37_at(0));
    RT_CHECK(rt_group_owners(&f, 0, 1, 1) == 1 && rt_ai_owners(&f) == 1);
    return 1;
}

static int launch_actual_projectile(void)
{
    struct ProjectileCreateInput_Compat input;
    int slot = -1;
    memset(&input, 0, sizeof(input));
    csb_v1_projectile_speed_normalization_set(0);
    input.category = PROJECTILE_CATEGORY_MAGICAL;
    input.subtype = PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
    input.associatedThing = 0xff83;
    input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
    input.mapIndex = 1;
    input.direction = 1;
    input.cell = 1;
    input.kineticEnergy = 80;
    input.attack = 40;
    input.stepEnergy = 10;
    input.currentTick = 100;
    RT_CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world, &input, &slot));
    RT_CHECK(slot == 0 && F0890g_ORCH_ValidateF0218ImpactOwner_Compat(&f.world, 0));
    return 1;
}

static int capture_projectile(ProjectileOwnerSnapshot *out)
{
    RT_CHECK(out && F0890g_ORCH_ValidateF0218ImpactOwner_Compat(&f.world, 0));
    out->physical = f.c14.eventIndex;
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
        &f.world.timeline, out->physical, &out->source, &out->payload));
    memcpy(&out->typed, &f.c14, sizeof(out->typed));
    memcpy(&out->live, &f.world.projectiles.entries[0], sizeof(out->live));
    memcpy(out->raw, f.rawC14, sizeof(out->raw));
    return 1;
}

static int projectile_unchanged(const ProjectileOwnerSnapshot *before)
{
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
        &f.world.timeline, before->physical, &source, &payload));
    RT_CHECK(source_event_equal(&source, &before->source) &&
             !memcmp(&payload, &before->payload, sizeof(payload)) &&
             !memcmp(&f.c14, &before->typed, sizeof(f.c14)) &&
             !memcmp(f.rawC14, before->raw, sizeof(f.rawC14)) &&
             !memcmp(&f.world.projectiles.entries[0], &before->live, sizeof(before->live)) &&
             F0890g_ORCH_ValidateF0218ImpactOwner_Compat(&f.world, 0));
    return 1;
}

static int prepare_sparse_native_owners(void)
{
    RT_CHECK(prepare_native_bootstrap(12));
    /* Repeated genuine delayed hurt requests are separate source C20s.
     * Their removal creates a distinguishing physical LIFO history. */
    for (int filler = 0; filler < 6; ++filler)
        RT_CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&f.world, 0));
    RT_CHECK(launch_actual_projectile());
    RT_CHECK(f.c14.eventIndex == 7 && rt_read(f.rawC14 + 6) == 7);
    for (int physical = 1; physical <= 6; ++physical)
        RT_CHECK(F0734_TIMELINE_NativeRemove_Compat(
            &f.world.timeline, physical, NULL, NULL));
    RT_CHECK(f.world.timeline.count == 2 &&
             f.world.timeline.nativePool.firstUnusedIndex == 6 &&
             f.c14.eventIndex > f.world.timeline.count && source_c37_at(0));
    return 1;
}

static void set_group_behavior(int behavior, int aiState)
{
    f.groups[0].behavior = (unsigned char)behavior;
    f.world.creatureAI[0].stateKind = aiState;
    rt_group_raw_active(&f, 0);
}

static int test_actual_bootstrap_wander_and_fright(void)
{
    ProjectileOwnerSnapshot projectile;
    struct RngState_Compat rng;
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    RT_CHECK(prepare_sparse_native_owners());
    RT_CHECK(capture_projectile(&projectile));
    memcpy(&rng, &f.world.masterRng, sizeof(rng));

    set_group_behavior(DM1_BEHAVIOR_FLEE, AI_STATE_FLEE);
    RT_CHECK(F0180_DM1_GROUP_StartWanderingOnLoadedChain_Compat(
        &f.world, THING_TYPE_GROUP << 10, 0, 1, 1));
    RT_CHECK(f.groups[0].behavior == DM1_BEHAVIOR_WANDER &&
             (rt_read(f.rawGroups + 14) & 15) == DM1_BEHAVIOR_WANDER &&
             f.world.creatureAI[0].stateKind == AI_STATE_WANDER);
    RT_CHECK(f.world.timeline.count == 3 && source_c37_at(0) && source_c37_at(6) &&
             f.world.timeline.nativePool.firstUnusedIndex == 5 &&
             f.world.timeline.nativePool.timeline[0] == 7 && projectile_unchanged(&projectile));
    RT_CHECK(!memcmp(&rng, &f.world.masterRng, sizeof(rng)));

    set_group_behavior(DM1_BEHAVIOR_ATTACK, AI_STATE_ATTACK);
    f.world.creatureAI[0].aspect[0] = 0x80;
    f.world.creatureAI[0].aspect[1] = 0x81;
    f.world.creatureAI[0].aspect[2] = 0xff;
    f.world.creatureAI[0].aspect[3] = 0x55;
    RT_CHECK(F0401_DM1_GROUP_CommitFrightened_Compat(&f.world, 0, 0, 1, 1, 9));
    RT_CHECK(f.groups[0].behavior == DM1_BEHAVIOR_FLEE &&
             (rt_read(f.rawGroups + 14) & 15) == DM1_BEHAVIOR_FLEE &&
             f.world.creatureAI[0].stateKind == AI_STATE_FLEE &&
             f.world.creatureAI[0].fearCounter == 9);
    RT_CHECK(f.world.creatureAI[0].aspect[0] == 0 &&
             f.world.creatureAI[0].aspect[1] == 1 &&
             f.world.creatureAI[0].aspect[2] == 0x7f &&
             f.world.creatureAI[0].aspect[3] == 0x55);
    /* F0181 scans physical slots0 then6, so F0237 leaves free head6;
     * F0180 immediately consumes6 again. It must not choose lowest-free0. */
    RT_CHECK(!F0731_TIMELINE_NativeSlotLookup_Compat(
        &f.world.timeline, 0, &source, &payload));
    RT_CHECK(f.world.timeline.count == 2 && source_c37_at(6) &&
             f.world.timeline.nativePool.firstUnusedIndex == 0 &&
             f.world.timeline.nativePool.timeline[0] == 7 &&
             f.world.timeline.nativePool.timeline[1] == 6 && projectile_unchanged(&projectile));
    RT_CHECK(!memcmp(&rng, &f.world.masterRng, sizeof(rng)) &&
             f.world.pc34CurrentProjectileEvent.phase == DM1_CURRENT_PROJECTILE_EVENT_NONE &&
             !f.world.pc34NativeTimelineFault);
    return 1;
}

static int test_full_queue_rejections_are_transactional(void)
{
    static ResidentTpFixture before;
    RT_CHECK(prepare_native_bootstrap(3));
    RT_CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&f.world, 0));
    RT_CHECK(launch_actual_projectile());
    set_group_behavior(DM1_BEHAVIOR_USELESS4, AI_STATE_FLEE);
    memcpy(&before, &f, sizeof(before));
    RT_CHECK(!F0180_DM1_GROUP_StartWanderingOnLoadedChain_Compat(
        &f.world, THING_TYPE_GROUP << 10, 0, 1, 1));
    RT_CHECK(!memcmp(&before, &f, sizeof(f)));

    RT_CHECK(prepare_native_bootstrap(3));
    RT_CHECK(launch_actual_projectile());
    /* Remove the real bootstrap C37, then fill every EVENT with C20/C49.
     * ATTACK cleanup now has no group event to free before replacement. */
    RT_CHECK(F0734_TIMELINE_NativeRemove_Compat(&f.world.timeline, 0, NULL, NULL));
    RT_CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&f.world, 0));
    RT_CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&f.world, 0));
    RT_CHECK(f.world.timeline.count == 3);
    set_group_behavior(DM1_BEHAVIOR_ATTACK, AI_STATE_ATTACK);
    f.world.creatureAI[0].aspect[0] = 0x80;
    memcpy(&before, &f, sizeof(before));
    RT_CHECK(!F0401_DM1_GROUP_CommitFrightened_Compat(&f.world, 0, 0, 1, 1, 9));
    RT_CHECK(!memcmp(&before, &f, sizeof(f)));
    return 1;
}

static int test_malformed_c14_rejections_are_transactional(void)
{
    static ResidentTpFixture before;
    for (int frightened = 0; frightened < 2; ++frightened) {
        RT_CHECK(prepare_sparse_native_owners());
        set_group_behavior(frightened ? DM1_BEHAVIOR_ATTACK : DM1_BEHAVIOR_USELESS4,
                           frightened ? AI_STATE_ATTACK : AI_STATE_FLEE);
        f.world.creatureAI[0].aspect[0] = 0x80;
        f.rawC14[4] ^= 1;
        memcpy(&before, &f, sizeof(before));
        int admitted = frightened
            ? F0401_DM1_GROUP_CommitFrightened_Compat(&f.world, 0, 0, 1, 1, 9)
            : F0180_DM1_GROUP_StartWanderingOnLoadedChain_Compat(
                &f.world, THING_TYPE_GROUP << 10, 0, 1, 1);
        RT_CHECK(!admitted && !memcmp(&before, &f, sizeof(f)));
    }
    return 1;
}

int main(void)
{
    if (!test_actual_bootstrap_wander_and_fright() ||
        !test_full_queue_rejections_are_transactional() ||
        !test_malformed_c14_rejections_are_transactional()) return 1;
    puts("PASS native F0195/F0180/F0401 source C37 continuation and transactions");
    return 0;
}
