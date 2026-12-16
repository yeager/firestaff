#include "theron_v1_scene_clock_source.h"

bool theron_v1_scene_clock_irq_begin(TheronV1SceneClock *clock,
    Theron_V1_CddaSequence *sequence, uint8_t status)
{
    return clock && theron_v1_source_cdda_irq_begin(&clock->irq, sequence, status);
}

Theron_V1_CddaIrqRoute theron_v1_scene_clock_irq_route(
    TheronV1SceneClock *clock, uint8_t zp08)
{
    return clock ? theron_v1_source_cdda_irq_route(&clock->irq, zp08)
                 : THERON_V1_CDDA_IRQ_INVALID;
}

bool theron_v1_scene_clock_irq_finish(TheronV1SceneClock *clock)
{
    return clock && theron_v1_source_cdda_irq_finish(&clock->irq, &clock->timer_28b7);
}

bool theron_v1_scene_clock_seed_first(TheronV1SceneClock *clock)
{
    if (!clock || clock->irq.stage || clock->phase != THERON_SCENE_CLOCK_IDLE)
        return false;
    Theron_V1_RngState seeded;
    clock->seed_first = clock->timer_28b7;
    theron_v1_source_rng_seed_samples(&seeded, clock->seed_first, 0);
    clock->rng.state_28b9 = seeded.state_28b9;
    clock->phase = THERON_SCENE_CLOCK_SEED_SECOND;
    return true;
}

bool theron_v1_scene_clock_seed_second(TheronV1SceneClock *clock)
{
    if (!clock || clock->irq.stage || clock->phase != THERON_SCENE_CLOCK_SEED_SECOND)
        return false;
    Theron_V1_RngState seeded;
    clock->seed_second = clock->timer_28b7;
    theron_v1_source_rng_seed_samples(&seeded, clock->seed_first, clock->seed_second);
    /* The low byte was already stored at the first read. */
    clock->rng.state_28ba = seeded.state_28ba;
    clock->rng.state_28bb = seeded.state_28bb;
    clock->phase = THERON_SCENE_CLOCK_SEEDED;
    return true;
}

bool theron_v1_scene_clock_wait_begin(TheronV1SceneClock *clock)
{
    if (!clock || clock->irq.stage || clock->phase != THERON_SCENE_CLOCK_SEEDED)
        return false;
    clock->wait_first = clock->timer_28b7;
    clock->phase = THERON_SCENE_CLOCK_WAIT;
    return true;
}

bool theron_v1_scene_clock_wait_poll(TheronV1SceneClock *clock)
{
    if (!clock || clock->irq.stage || clock->phase != THERON_SCENE_CLOCK_WAIT ||
        clock->wait_first == clock->timer_28b7)
        return false;
    clock->phase = THERON_SCENE_CLOCK_WAIT_RETURNED;
    return true;
}

bool theron_v1_scene_clock_clear(TheronV1SceneClock *clock)
{
    if (!clock || clock->irq.stage || clock->phase != THERON_SCENE_CLOCK_WAIT_RETURNED)
        return false;
    clock->timer_28b7 = 0;
    clock->phase = THERON_SCENE_CLOCK_RUNNING;
    return true;
}
