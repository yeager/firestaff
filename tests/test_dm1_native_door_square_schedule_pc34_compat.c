/* Source-shaped fixture; exercises actual live F0890i, not save export.
 * TIMELINE.C F0238 merges square effects and frees/reuses physical EVENTs.
 */
#define main native_group_fixture_unused_main
#include "test_dm1_native_group_continuation_pc34_compat.c"
#undef main
#include "dm1_pc34_door_square_native_timeline.h"
#include <limits.h>

static struct TimelineEvent_Compat square_event(int type, int effect, unsigned tick)
{
    struct TimelineEvent_Compat e;
    memset(&e, 0, sizeof(e));
    e.kind = TIMELINE_EVENT_SQUARE_STATE;
    e.fireAtTick = tick;
    e.mapIndex = 0; e.mapX = 0; e.mapY = 1;
    e.aux0 = type; e.aux1 = effect; e.aux4 = 117;
    return e;
}
static struct TimelineEvent_Compat animation_event(int effect, unsigned tick)
{
    struct TimelineEvent_Compat e = square_event(DM1_EVENT_DOOR, effect, tick);
    e.kind = TIMELINE_EVENT_DOOR_ANIMATE;
    e.aux0 = -1; /* Actual F0713 host field, never native Type. */
    return e;
}
static int expect_source(int physical, int type, int effect, int priority)
{
    struct DM1_Event_V1 raw;
    struct TimelineEvent_Compat host;
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
        &f.world.timeline, physical, &raw, &host));
    RT_CHECK(raw.type == type && raw.priority == priority &&
             raw.b_mapX == 0 && raw.b_mapY == 1 && raw.c_cell == 0 &&
             raw.c_effect == effect &&
             DM1_PC34_DoorSquare_BindingMatches(&raw, &host));
    return 1;
}
static int test_actual_sparse_merge_delete(void)
{
    ProjectileOwnerSnapshot projectile;
    struct TimelineEvent_Compat e;
    struct TimelineQueue_Compat before;
    RT_CHECK(prepare_sparse_native_owners() && capture_projectile(&projectile));
    RT_CHECK(f.world.timeline.nativePool.firstUnusedIndex == 6);
    e = animation_event(DM1_EFFECT_SET, 105);
    RT_CHECK(F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world, &e));
    RT_CHECK(expect_source(6, DM1_EVENT_DOOR_ANIMATION, DM1_EFFECT_SET, 117));
    e.aux1 = DM1_EFFECT_CLEAR; e.aux4 = 99;
    RT_CHECK(F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world, &e));
    /* Merge changes only effect, retaining old priority and physical row. */
    RT_CHECK(f.world.timeline.count == 3 &&
             expect_source(6, DM1_EVENT_DOOR_ANIMATION, DM1_EFFECT_CLEAR, 117));
    e = square_event(DM1_EVENT_DOOR, DM1_EFFECT_TOGGLE, 105);
    e.aux4 = 91;
    RT_CHECK(F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world, &e));
    RT_CHECK(f.world.timeline.count == 3 &&
             expect_source(6, DM1_EVENT_DOOR, DM1_EFFECT_SET, 91));
    e = animation_event(DM1_EFFECT_CLEAR, 105);
    before = f.world.timeline;
    RT_CHECK(F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world, &e));
    RT_CHECK(!memcmp(&before, &f.world.timeline, sizeof(before)));
    e = square_event(DM1_EVENT_DOOR, DM1_EFFECT_CLEAR, 106);
    RT_CHECK(F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world, &e));
    RT_CHECK(expect_source(5, DM1_EVENT_DOOR, DM1_EFFECT_CLEAR, 117));
    e = animation_event(DM1_EFFECT_SET, 107);
    RT_CHECK(F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world, &e));
    RT_CHECK(expect_source(4, DM1_EVENT_DOOR_ANIMATION, DM1_EFFECT_SET, 117));
    e.kind = TIMELINE_EVENT_DOOR_DESTRUCTION;
    e.fireAtTick = 109; e.aux0 = 5; e.aux1 = 50;
    e.aux2 = 9; e.aux3 = PROJECTILE_OWNER_CREATURE; e.cell = 3; e.aux4 = 0;
    RT_CHECK(F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world, &e));
    /* Source scans physical 4,5,6 and frees all three, then pops last=6. */
    RT_CHECK(f.world.timeline.count == 3 &&
             expect_source(6, DM1_EVENT_DOOR_DESTRUCTION, 0, 0) &&
             f.world.timeline.nativePool.firstUnusedIndex == 5 &&
             projectile_unchanged(&projectile));
    return 1;
}
static int test_square_cell_merge(void)
{
    struct TimelineEvent_Compat e;
    struct DM1_Event_V1 raw;
    struct TimelineEvent_Compat host;
    RT_CHECK(prepare_sparse_native_owners());
    e = square_event(DM1_EVENT_WALL, DM1_EFFECT_SET, 105); e.cell = 2;
    RT_CHECK(F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world, &e));
    e.cell = 3; e.kind = TIMELINE_EVENT_SENSOR_DELAYED;
    RT_CHECK(F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world, &e));
    RT_CHECK(f.world.timeline.count == 4);
    e.cell = 2; e.aux1 = DM1_EFFECT_CLEAR; e.aux4 = 13;
    RT_CHECK(F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world, &e));
    RT_CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline, 6, &raw, &host));
    RT_CHECK(raw.type == DM1_EVENT_WALL && raw.c_cell == 2 &&
             raw.c_effect == DM1_EFFECT_CLEAR && raw.priority == 117 &&
             host.aux4 == 117 && host.aux1 == DM1_EFFECT_CLEAR);
    e = square_event(DM1_EVENT_PIT, DM1_EFFECT_TOGGLE, 106);
    RT_CHECK(F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world, &e));
    e.aux0 = DM1_EVENT_CORRIDOR; e.aux1 = DM1_EFFECT_CLEAR;
    RT_CHECK(F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world, &e));
    RT_CHECK(expect_source(4, DM1_EVENT_PIT, DM1_EFFECT_CLEAR, 117));
    return 1;
}
static int reject_unchanged(const struct TimelineEvent_Compat *e)
{
    struct TimelineQueue_Compat before = f.world.timeline;
    struct DungeonProjectile_Compat typed = f.c14;
    struct ProjectileInstance_Compat live = f.world.projectiles.entries[0];
    unsigned char raw[8];
    struct DM1_Event_V1 output, sentinel;
    memset(&sentinel, 0x5a, sizeof(sentinel)); output = sentinel;
    memcpy(raw, f.rawC14, sizeof(raw));
    RT_CHECK(!DM1_PC34_DoorSquare_PackNew(e, &output) &&
             !memcmp(&output, &sentinel, sizeof(output)));
    RT_CHECK(!F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world, e));
    RT_CHECK(!memcmp(&before, &f.world.timeline, sizeof(before)) &&
             !memcmp(&typed, &f.c14, sizeof(typed)) &&
             !memcmp(&live, &f.world.projectiles.entries[0], sizeof(live)) &&
             !memcmp(raw, f.rawC14, sizeof(raw)));
    return 1;
}
static int test_integer_admission_matrix(void)
{
    const int invalidByte[] = { INT_MIN, -1, 256, INT_MAX };
    const int invalidCell[] = { INT_MIN, -1, 4, 256, INT_MAX };
    const int invalidEffect[] = { INT_MIN, -1, 3, 256, INT_MAX };
    const unsigned invalidTick[] = { UINT32_C(0x01000000), UINT32_MAX };
    struct TimelineEvent_Compat base, e;
    struct DM1_Event_V1 raw;
    RT_CHECK(prepare_sparse_native_owners());
    base = square_event(DM1_EVENT_WALL, DM1_EFFECT_TOGGLE, 105); base.cell = 3;
    for (unsigned i = 0; i < sizeof(invalidByte)/sizeof(invalidByte[0]); ++i) {
        e = base; e.mapIndex = invalidByte[i]; RT_CHECK(reject_unchanged(&e));
        e = base; e.mapX = invalidByte[i]; RT_CHECK(reject_unchanged(&e));
        e = base; e.mapY = invalidByte[i]; RT_CHECK(reject_unchanged(&e));
        e = base; e.aux4 = invalidByte[i]; RT_CHECK(reject_unchanged(&e));
    }
    for (unsigned i = 0; i < sizeof(invalidCell)/sizeof(invalidCell[0]); ++i) {
        e = base; e.cell = invalidCell[i]; RT_CHECK(reject_unchanged(&e));
    }
    for (unsigned i = 0; i < sizeof(invalidEffect)/sizeof(invalidEffect[0]); ++i) {
        e = base; e.aux1 = invalidEffect[i]; RT_CHECK(reject_unchanged(&e));
    }
    for (unsigned i = 0; i < sizeof(invalidTick)/sizeof(invalidTick[0]); ++i) {
        e = base; e.fireAtTick = invalidTick[i]; RT_CHECK(reject_unchanged(&e));
    }
    e = base; e.aux0 = DM1_EVENT_CORRIDOR - 1; RT_CHECK(reject_unchanged(&e));
    e = base; e.aux0 = DM1_EVENT_DOOR + 1; RT_CHECK(reject_unchanged(&e));
    e = base; e.aux2 = DM1_EVENT_PIT; RT_CHECK(reject_unchanged(&e));
    e = animation_event(DM1_EFFECT_TOGGLE, 105); RT_CHECK(reject_unchanged(&e));
    e = square_event(DM1_EVENT_PIT, DM1_EFFECT_SET, 105); e.cell = 1;
    RT_CHECK(reject_unchanged(&e));
    e = animation_event(DM1_EFFECT_CLEAR, UINT32_C(0x00ffffff));
    e.mapIndex = e.mapX = e.mapY = e.aux4 = 255;
    RT_CHECK(DM1_PC34_DoorSquare_PackNew(&e, &raw) &&
             raw.map_time == UINT32_MAX && raw.priority == 255 &&
             raw.b_mapX == 255 && raw.b_mapY == 255);
    e = square_event(DM1_EVENT_DOOR, 0, 0); e.kind = TIMELINE_EVENT_DOOR_DESTRUCTION;
    e.aux4 = 1; RT_CHECK(reject_unchanged(&e));
    e.aux4 = 0; e.cell = 4; RT_CHECK(reject_unchanged(&e));
    RT_CHECK(!DM1_PC34_DoorSquare_PackNew(NULL, &raw) &&
             !DM1_PC34_DoorSquare_PackNew(&base, NULL) &&
             !F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world, NULL));
    return 1;
}
static int test_current_opaque_binding(void)
{
    struct TimelineEvent_Compat e;
    struct DM1_Event_V1 source, before;
    const int types[] = { DM1_EVENT_CORRIDOR, DM1_EVENT_FAKEWALL,
        DM1_EVENT_TELEPORTER, DM1_EVENT_PIT, DM1_EVENT_DOOR };
    for (unsigned i = 0; i < sizeof(types)/sizeof(types[0]); ++i) {
        e = square_event(types[i], DM1_EFFECT_TOGGLE, 105);
        RT_CHECK(DM1_PC34_DoorSquare_PackNew(&e, &source));
        source.c_cell = 0xa5; before = source;
        RT_CHECK(DM1_PC34_DoorSquare_BindingMatches(&source, &e) &&
                 !memcmp(&before, &source, sizeof(source)));
        e.aux1 = DM1_EFFECT_CLEAR;
        RT_CHECK(!DM1_PC34_DoorSquare_BindingMatches(&source, &e));
    }
    e = animation_event(DM1_EFFECT_CLEAR, 105);
    RT_CHECK(DM1_PC34_DoorSquare_PackNew(&e, &source));
    source.c_cell = 0xff;
    RT_CHECK(DM1_PC34_DoorSquare_BindingMatches(&source, &e));
    e.kind = TIMELINE_EVENT_DOOR_DESTRUCTION; e.aux4 = 0;
    RT_CHECK(DM1_PC34_DoorSquare_PackNew(&e, &source));
    source.c_cell = 0xa5; source.c_effect = 0xfe; source.priority = 77; e.aux4 = 77;
    RT_CHECK(DM1_PC34_DoorSquare_BindingMatches(&source, &e));
    e.aux4 = 76; RT_CHECK(!DM1_PC34_DoorSquare_BindingMatches(&source, &e));
    e = square_event(DM1_EVENT_WALL, DM1_EFFECT_SET, 105); e.cell = 2;
    RT_CHECK(DM1_PC34_DoorSquare_PackNew(&e, &source));
    source.c_cell = 3; RT_CHECK(!DM1_PC34_DoorSquare_BindingMatches(&source, &e));
    source.c_cell = 2; source.type = DM1_EVENT_PIT;
    RT_CHECK(!DM1_PC34_DoorSquare_BindingMatches(&source, &e));
    return 1;
}
static int test_full_source_rejects_merge_before_mutation(void)
{
    struct TimelineEvent_Compat e = animation_event(DM1_EFFECT_SET, 105);
    struct TimelineQueue_Compat before;
    RT_CHECK(rt_init(&f, 0));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline, 100, 1));
    RT_CHECK(F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world, &e));
    before = f.world.timeline; e.aux1 = DM1_EFFECT_CLEAR;
    RT_CHECK(!F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world, &e) &&
             !memcmp(&before, &f.world.timeline, sizeof(before)));
    return 1;
}
int main(void)
{
    if (!test_actual_sparse_merge_delete() || !test_square_cell_merge() ||
        !test_integer_admission_matrix() || !test_current_opaque_binding() ||
        !test_full_source_rejects_merge_before_mutation()) return 1;
    puts("PASS native live door/square scheduling, physical merges and strict admission");
    return 0;
}
