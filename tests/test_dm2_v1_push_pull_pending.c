#include "dm2_v1_push_pull_pending.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <string.h>

static DM2_V1_PushPullPending fixture(void)
{
    DM2_V1_PushPullPending pending;
    memset(&pending, 0, sizeof(pending));
    pending.active = 1;
    pending.ticks = 4;
    pending.map = 11;
    pending.party_x = 7;
    pending.party_y = 9;
    pending.party_dir = 2;
    pending.party_absdir = 2;
    pending.from_x = 7;
    pending.from_y = 10;
    pending.creature = 0x1234u;
    pending.command = 3;
    return pending;
}

int main(void)
{
    DM2_V1_PushPullPending pending = fixture();
    /* startend.cpp reenters when v1e025c is one, after three waits here. */
    assert(dm2_v1_push_pull_pending_tick(
        &pending, 11, 7, 9, 2, 2, 0x1234u) == 0 && pending.ticks == 3);
    assert(dm2_v1_push_pull_pending_tick(
        &pending, 11, 7, 9, 2, 2, 0x1234u) == 0 && pending.ticks == 2);
    assert(dm2_v1_push_pull_pending_tick(
        &pending, 11, 7, 9, 2, 2, 0x1234u) == 0 && pending.ticks == 1);
    assert(dm2_v1_push_pull_pending_tick(
        &pending, 11, 7, 9, 2, 2, 0x1234u) == 1 &&
           !pending.active && pending.ticks == 0);
    assert(dm2_v1_push_pull_pending_tick(
        &pending, 11, 7, 9, 2, 2, 0x1234u) == 0);

    /* The source validates these fields at reentry, not during the wait. */
    pending = fixture();
    pending.ticks = 2;
    assert(dm2_v1_push_pull_pending_tick(
        &pending, 12, 8, 9, 1, 1, 0xffffu) == 0);
    assert(dm2_v1_push_pull_pending_tick(
        &pending, 12, 7, 9, 2, 2, 0x1234u) == -1 && !pending.active);
    pending = fixture(); pending.ticks = 1;
    assert(dm2_v1_push_pull_pending_tick(
        &pending, 11, 8, 9, 2, 2, 0x1234u) == -1);
    pending = fixture(); pending.ticks = 1;
    assert(dm2_v1_push_pull_pending_tick(
        &pending, 11, 7, 9, 1, 2, 0x1234u) == -1);
    pending = fixture(); pending.ticks = 1;
    assert(dm2_v1_push_pull_pending_tick(
        &pending, 11, 7, 9, 2, 1, 0x1234u) == -1);
    pending = fixture(); pending.ticks = 1;
    assert(dm2_v1_push_pull_pending_tick(
        &pending, 11, 7, 9, 2, 2, 0x4321u) == -1 && !pending.active);
    return 0;
}
