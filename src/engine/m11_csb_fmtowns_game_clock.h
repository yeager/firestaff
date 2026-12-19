#ifndef M11_CSB_FMTOWNS_GAME_CLOCK_H
#define M11_CSB_FMTOWNS_GAME_CLOCK_H

#include <stdint.h>

/* ReDMCSB GAMELOOP.C:47 and TOWNSIO.C F2262/F2263: ten Timer-A
 * callbacks at 18 * (1024 - 100) microseconds gate an idle game tick.
 * Preserve fractional milliseconds across host ticks. */
#define M11_CSB_FMTOWNS_GAME_TICK_US (10u * 18u * (1024u - 100u))

typedef struct {
    uint32_t remainder;
    uint32_t speed;
} M11_CsbFmtownsGameClock;

static inline void m11_csb_fmtowns_game_clock_reset(
    M11_CsbFmtownsGameClock *clock, int speed)
{
    if (speed < 50) speed = 50;
    if (speed > 400) speed = 400;
    clock->speed = (uint32_t)speed;
    clock->remainder = clock->speed * 500u;
}

static inline uint32_t m11_csb_fmtowns_game_clock_peek(
    const M11_CsbFmtownsGameClock *clock)
{
    return (clock->remainder + M11_CSB_FMTOWNS_GAME_TICK_US * 100u) /
           (clock->speed * 1000u);
}

static inline void m11_csb_fmtowns_game_clock_consume(
    M11_CsbFmtownsGameClock *clock)
{
    clock->remainder = (clock->remainder +
        M11_CSB_FMTOWNS_GAME_TICK_US * 100u) % (clock->speed * 1000u);
}

#endif
