#include "theron_v1_scene_clock_source.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void irq(TheronV1SceneClock *clock, Theron_V1_CddaSequence *sequence,
                uint8_t status, uint8_t busy)
{
    bool began = theron_v1_scene_clock_irq_begin(clock, sequence, status);
    assert(began == !(status & 4u));
    if (began) {
        assert(!theron_v1_scene_clock_seed_first(clock));
        assert(!theron_v1_scene_clock_seed_second(clock));
        assert(!theron_v1_scene_clock_wait_poll(clock));
        assert(!theron_v1_scene_clock_clear(clock));
        assert(theron_v1_scene_clock_irq_route(clock, busy) ==
            (busy ? THERON_V1_CDDA_IRQ_BUSY : THERON_V1_CDDA_IRQ_DISPLAY));
        assert(theron_v1_scene_clock_irq_finish(clock));
    }
}

int main(void)
{
    for (unsigned first = 0; first < 256; ++first) {
        for (unsigned steps = 0; steps < 256; ++steps) {
            TheronV1SceneClock clock = {0};
            Theron_V1_CddaSequence sequence = {0};
            clock.timer_28b7 = (uint8_t)first;
            clock.rng = (Theron_V1_RngState){0x11, 0x22, 0x33};
            assert(theron_v1_scene_clock_seed_first(&clock));
            assert(clock.rng.state_28ba == 0x22 && clock.rng.state_28bb == 0x33);
            /* Explicit observed interrupts can occur between the two reads. */
            for (unsigned i = 0; i < steps; ++i) irq(&clock, &sequence, 0, i & 1u);
            irq(&clock, &sequence, 4, 0);
            assert(clock.timer_28b7 == (uint8_t)(first + steps));
            Theron_V1_RngState expected;
            theron_v1_source_rng_seed_samples(&expected, (uint8_t)first,
                (uint8_t)(first + steps));
            assert(theron_v1_scene_clock_seed_second(&clock));
            assert(!memcmp(&clock.rng, &expected, sizeof expected));
            assert(theron_v1_scene_clock_wait_begin(&clock));
            assert(!theron_v1_scene_clock_wait_poll(&clock));
            assert(!theron_v1_scene_clock_clear(&clock));
            irq(&clock, &sequence, 0, 0);
            assert(theron_v1_scene_clock_wait_poll(&clock));
            /* A further IRQ may occur before the actual STZ instruction. */
            irq(&clock, &sequence, 0, 1);
            assert(theron_v1_scene_clock_clear(&clock));
            assert(clock.timer_28b7 == 0 && clock.phase == THERON_SCENE_CLOCK_RUNNING);
            irq(&clock, &sequence, 0, 0);
            assert(clock.timer_28b7 == 1);
        }
    }
    puts("PASS: live source IRQ, seed reads, wait and timer clear");
    return 0;
}
