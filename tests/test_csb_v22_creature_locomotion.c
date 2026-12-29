#include "csb_v22_creature_locomotion.h"
#include <assert.h>
#include <stdint.h>

int main(void)
{
    CSB_V22_LocomotionTracker t = {0};
    assert(csb_v22_creature_locomotion(&t, 0, 1, 24, 2, 3, 4, 10) == 0);
    assert(csb_v22_creature_locomotion(&t, 0, 1, 24, 2, 3, 4, 11) == 0);
    /* Repeated renders at one simulation tick do not start a walk. */
    assert(csb_v22_creature_locomotion(&t, 0, 1, 24, 9, 3, 4, 11) == 0);
    assert(csb_v22_creature_locomotion(&t, 0, 1, 24, 2, 3, 4, 11) == 0);
    assert(csb_v22_creature_locomotion(&t, 0, 1, 24, 3, 3, 4, 12) == 1);
    assert(csb_v22_creature_locomotion(&t, 0, 1, 24, 3, 3, 4, 12) == 1);
    float decay = csb_v22_creature_locomotion(&t, 0, 1, 24, 3, 3, 4, 15);
    assert(decay > 0.49f && decay < 0.51f);
    assert(csb_v22_creature_locomotion(&t, 0, 1, 24, 3, 3, 4, 18) == 0);
    assert(csb_v22_creature_locomotion(&t, 0, 1, 24, 3, 3, 2, 19) == 1);
    assert(csb_v22_creature_locomotion(&t, 0, 2, 24, 3, 3, 2, 19) == 0);
    assert(csb_v22_creature_locomotion(&t, 0, 1, 24, 8, 8, 1, 50) == 0);
    assert(csb_v22_creature_locomotion(&t, 1, 1, 10, 0, 0, 4, UINT32_MAX) == 0);
    assert(csb_v22_creature_locomotion(&t, 1, 1, 10, 1, 0, 4, 0) == 1);
    assert(csb_v22_creature_locomotion(&t, 1, 1, 10, 1, 0, 4, 6) == 0);
    assert(csb_v22_creature_locomotion(&t, 1, 1, 10, 1, 0, 5, 6) == 0);
    for (uint32_t i = 0; i < 128; ++i)
        assert(csb_v22_creature_locomotion(&t, i + 100, 1, 10, 0, 0, 4, 60) == 0);
    return 0;
}
