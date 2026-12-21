#include "dm1_v1_vblank_timing.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

static void test_rational_retrace_deadlines(void)
{
    static const uint64_t expected[] = {
        15u, 29u, 43u, 58u, 72u, 86u, 100u, 115u
    };
    uint64_t elapsed = 0u;
    size_t index;

    for (index = 0u; index < sizeof(expected) / sizeof(expected[0]); ++index) {
        const uint64_t deadline =
            DM1_V1_VBlankTiming_NextVgaRetraceDeadlineMs(elapsed);
        assert(deadline == expected[index]);
        assert(deadline > elapsed);
        elapsed = deadline;
    }
}

static void test_missed_retraces_wait_for_a_future_tick(void)
{
    const uint64_t stalledPresentMs = 50u;
    const uint64_t nextDeadlineMs =
        DM1_V1_VBlankTiming_NextVgaRetraceDeadlineMs(stalledPresentMs);

    /* A render that returns after the 29ms and 43ms retraces must not make
     * the following door image eligible immediately at 50ms. */
    assert(nextDeadlineMs == 58u);
    assert(nextDeadlineMs > stalledPresentMs);

    /* Once that frame is emitted at 58ms, the scheduler preserves the
     * original rational 70Hz phase and advances to the 72ms retrace. */
    assert(DM1_V1_VBlankTiming_NextVgaRetraceDeadlineMs(nextDeadlineMs) ==
           72u);
}

static void test_large_elapsed_time_saturates(void)
{
    assert(DM1_V1_VBlankTiming_NextVgaRetraceDeadlineMs(UINT64_MAX) ==
           UINT64_MAX);
}

static void test_present_consumes_retrace_wait(void)
{
    assert(DM1_V1_VBlankTiming_VgaWaitAfterPresentMs(0u, 0u) == 15u);
    assert(DM1_V1_VBlankTiming_VgaWaitAfterPresentMs(15u, 23u) == 6u);
    /* A 60 Hz host present can already have crossed the source retrace. */
    assert(DM1_V1_VBlankTiming_VgaWaitAfterPresentMs(0u, 17u) == 0u);
    assert(DM1_V1_VBlankTiming_VgaWaitAfterPresentMs(17u, 34u) == 0u);
    assert(DM1_V1_VBlankTiming_VgaWaitAfterPresentMs(50u, 58u) == 0u);
    assert(DM1_V1_VBlankTiming_VgaWaitAfterPresentMs(15u, 14u) == 14u);
}

int main(void)
{
    test_rational_retrace_deadlines();
    test_missed_retraces_wait_for_a_future_tick();
    test_large_elapsed_time_saturates();
    test_present_consumes_retrace_wait();
    puts("PASS dm1_v1_vga_retrace_timing");
    return 0;
}
