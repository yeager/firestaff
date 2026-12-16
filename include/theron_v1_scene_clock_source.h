#ifndef THERON_V1_SCENE_CLOCK_SOURCE_H
#define THERON_V1_SCENE_CLOCK_SOURCE_H

#include "theron_v1_cdda_irq_source.h"
#include "theron_v1_startup_timer_source.h"

/* Live source-owned timer and RNG bytes. Initialize these from the caller's
 * source state. The remaining fields start at zero. IRQs are delivered
 * explicitly with the observed VDC status. No host clock is inferred. */
typedef struct {
    uint8_t timer_28b7;
    Theron_V1_RngState rng;
    Theron_V1_CddaIrq irq;
    uint8_t phase, seed_first, seed_second, wait_first;
} TheronV1SceneClock;

enum {
    THERON_SCENE_CLOCK_IDLE,
    THERON_SCENE_CLOCK_SEED_SECOND,
    THERON_SCENE_CLOCK_SEEDED,
    THERON_SCENE_CLOCK_WAIT,
    THERON_SCENE_CLOCK_WAIT_RETURNED,
    THERON_SCENE_CLOCK_RUNNING
};

/* IRQ calls preserve the source order. The caller performs display work and
 * the joypad call between route and finish, as in the original IRQ. */
bool theron_v1_scene_clock_irq_begin(TheronV1SceneClock *clock,
    Theron_V1_CddaSequence *sequence, uint8_t vdc_status);
Theron_V1_CddaIrqRoute theron_v1_scene_clock_irq_route(
    TheronV1SceneClock *clock, uint8_t zp08);
bool theron_v1_scene_clock_irq_finish(TheronV1SceneClock *clock);

/* At the two $464A/$4650 reads, including the intervening low-byte write.
 * Other IRQs may run between calls. A false result leaves state unchanged. */
bool theron_v1_scene_clock_seed_first(TheronV1SceneClock *clock);
bool theron_v1_scene_clock_seed_second(TheronV1SceneClock *clock);

/* At the $4526/$452C wait, preserve the first read across polling. The
 * clear at $4053 is a separate event after the wait returns. */
bool theron_v1_scene_clock_wait_begin(TheronV1SceneClock *clock);
bool theron_v1_scene_clock_wait_poll(TheronV1SceneClock *clock);
bool theron_v1_scene_clock_clear(TheronV1SceneClock *clock);

#endif
