#include "../src/engine/m11_csb_fmtowns_game_clock.h"

#include <stdio.h>

static int check_clock(int speed, int asleep, unsigned int ticks, unsigned int expected)
{
    M11_CsbFmtownsGameClock clock;
    unsigned int elapsed = 0u;
    unsigned int index;
    m11_csb_fmtowns_game_clock_reset(&clock, speed);
    m11_csb_fmtowns_game_clock_set_asleep(&clock, asleep);
    for (index = 0u; index < ticks; ++index) {
        const unsigned int interval = m11_csb_fmtowns_game_clock_peek(&clock);
        if (!interval) return 1;
        elapsed += interval;
        m11_csb_fmtowns_game_clock_consume(&clock);
    }
    if (elapsed != expected) {
        fprintf(stderr, "F31 clock speed %d: %u ms, expected %u ms\n",
                speed, elapsed, expected);
        return 1;
    }
    return 0;
}

int main(void)
{
    /* Twenty-five ticks cover the exact 166.32 ms fractional cycle. */
    return check_clock(100, 0, 25u, 4158u) |
           check_clock(200, 0, 25u, 2079u) |
           check_clock(50, 0, 25u, 8316u) |
           check_clock(400, 0, 50u, 2079u) |
           /* Asleep a tick is one Timer-A period, 16.632 ms. */
           check_clock(100, 1, 250u, 4158u) |
           check_clock(400, 1, 500u, 2079u);
}
