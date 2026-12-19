#ifndef NEXUS_V1_FRAME_CLOCK_H
#define NEXUS_V1_FRAME_CLOCK_H

#include <stdint.h>

/* Nominal 60 Hz Saturn frame cadence in an integer-millisecond host loop.
 * Carry the division remainder so successive frames retain the source rate.
 * The speed setting is a host percentage. */
typedef struct {
    uint32_t denominator;
    uint32_t remainder;
} Nexus_V1_FrameClock;

static inline void nexus_v1_frame_clock_set_speed(Nexus_V1_FrameClock *clock, int percent)
{
    uint32_t denominator;
    if (!clock) return;
    if (percent <= 0) percent = 100;
    if (percent < 50) percent = 50;
    if (percent > 400) percent = 400;
    denominator = 60U * (uint32_t)percent;
    if (clock->denominator != denominator) {
        clock->denominator = denominator;
        clock->remainder = 0;
    }
}

static inline uint32_t nexus_v1_frame_clock_interval(const Nexus_V1_FrameClock *clock)
{
    return clock && clock->denominator ?
        (100000U + clock->remainder) / clock->denominator : 0U;
}

static inline void nexus_v1_frame_clock_consume(Nexus_V1_FrameClock *clock)
{
    if (clock && clock->denominator)
        clock->remainder = (100000U + clock->remainder) % clock->denominator;
}

#endif
