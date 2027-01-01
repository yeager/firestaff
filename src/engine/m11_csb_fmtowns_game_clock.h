#ifndef M11_CSB_FMTOWNS_GAME_CLOCK_H
#define M11_CSB_FMTOWNS_GAME_CLOCK_H

#include <stdint.h>

/* ReDMCSB GAMELOOP.C:47 and TOWNSIO.C F2262/F2263: ten Timer-A
 * callbacks at 18 * (1024 - 100) microseconds gate an idle game tick.
 * Preserve fractional milliseconds across host ticks. */
#define M11_CSB_FMTOWNS_TIMER_A_US (18u * (1024u - 100u))
#define M11_CSB_FMTOWNS_GAME_CALLBACKS 10u

typedef struct {
    uint32_t remainder;
    uint32_t speed;
    uint32_t tickUs;
} M11_CsbFmtownsGameClock;

static inline void m11_csb_fmtowns_game_clock_reset(
    M11_CsbFmtownsGameClock *clock, int speed)
{
    if (speed < 50) speed = 50;
    if (speed > 400) speed = 400;
    clock->speed = (uint32_t)speed;
    clock->remainder = clock->speed * 500u;
    clock->tickUs = M11_CSB_FMTOWNS_GAME_CALLBACKS * M11_CSB_FMTOWNS_TIMER_A_US;
}

/* COMMAND.C F0380:2347 sets the wait maximum (G0318) to 0 until CHAMPION.C
 * F0314:1396 wakes the party, so F2262 ends the wait on its first callback. */
static inline void m11_csb_fmtowns_game_clock_set_asleep(
    M11_CsbFmtownsGameClock *clock, int asleep)
{
    clock->tickUs = (asleep ? 1u : M11_CSB_FMTOWNS_GAME_CALLBACKS) *
                    M11_CSB_FMTOWNS_TIMER_A_US;
}

static inline uint32_t m11_csb_fmtowns_game_clock_peek(
    const M11_CsbFmtownsGameClock *clock)
{
    return (clock->remainder + clock->tickUs * 100u) /
           (clock->speed * 1000u);
}

static inline void m11_csb_fmtowns_game_clock_consume(
    M11_CsbFmtownsGameClock *clock)
{
    clock->remainder = (clock->remainder +
        clock->tickUs * 100u) % (clock->speed * 1000u);
}

#endif
