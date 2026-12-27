#include "dm2_v1_runtime.h"

#include <stdio.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "line %d: %s\n", __LINE__, #c); return 1; } } while (0)

int main(void)
{
    DM2_V1_WoundRuntimeTestReceipt r;
    CHECK(dm2_v1_runtime_test_wound(100, 0x3f, 3, 1, &r));
    CHECK(r.resolved > 0 && r.pending == r.resolved);
    CHECK(r.hp_before == 1000 && r.hp_after == 1000 - r.resolved);
    CHECK(r.injury && !r.body_before && r.body_after == r.injury);
    CHECK(!r.sleeping_after && r.timer_after >= 0);
    CHECK(!r.pending_after && !r.injury_after);

    /* Type zero bypasses armor and does not wake the party. */
    CHECK(dm2_v1_runtime_test_wound(20, 0x3f, 0, 1, &r));
    CHECK(r.resolved == 20 && r.hp_after == 980);
    CHECK(!r.injury && !r.body_after && r.sleeping_after);
    CHECK(!r.pending_after && !r.injury_after && r.timer_after >= 0);
    return 0;
}
