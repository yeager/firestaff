#include "nexus_v1_saturn_stats.h"

#include <stdio.h>

int main(void)
{
    {
        /* 06035166 initializes these three source clock cells to zero. */
        Nexus_V1_SaturnStatClock clock = {0, 0, 0};
        for (int step = 0; step < 1152; ++step) {
            int event;
            int32_t argument;
            if (!nexus_v1_saturn_stat_clock_step(&clock, 1, &event, &argument) ||
                event != (step == 127 || step == 1023) ||
                (step == 127 && argument != 64) ||
                (step == 1023 && argument != 32)) return 1;
        }
    }
    {
        /* Initial clock state and event frames from the Ymir control trace. */
        Nexus_V1_SaturnStatClock clock = {84, 8, 2};
        static const int frames[] = {939, 1963, 2987};
        static const int arguments[] = {96, 16, 80};
        int count = 0;
        for (int frame = 0; frame < 3000; ++frame) {
            int event;
            int32_t argument;
            if (!nexus_v1_saturn_stat_clock_step(&clock, 1, &event, &argument))
                return 1;
            if (event) {
                if (count >= 3 || frames[count] != frame ||
                    arguments[count] != argument) return 1;
                ++count;
            }
        }
        if (count != 3) return 1;
        {
            Nexus_V1_SaturnStatClock before = clock;
            int event = 7;
            int32_t argument = 9;
            if (nexus_v1_saturn_stat_clock_step(&clock, 9, &event, &argument) ||
                clock.accumulator != before.accumulator ||
                clock.countdown != before.countdown || clock.phase != before.phase ||
                event != 7 || argument != 9) return 1;
        }
    }
    /* Costs and writes observed at 0603614e and 06036158 in the
     * four-champion Ymir capture. The modifier word is -1 in all slots. */
    static const int costs[] = {-1, 11, -2, -1};
    for (int slot = 0; slot < 4; ++slot) {
        int stamina = slot == 0 ? 65 : 66;
        const int expected[] = {stamina + 1, stamina - 2, stamina, stamina + 1};
        for (int i = 0; i < 4; ++i) {
            Nexus_V1_SaturnStaminaResult result;
            if (!nexus_v1_saturn_stamina_step(stamina, 67, costs[i], -1, &result) ||
                !result.wrote_stamina || !result.update_flags || result.exhausted ||
                result.written_stamina != expected[i] || result.stamina != expected[i])
                return 1;
            stamina = result.stamina;
        }
        {
            int32_t mana;
            if (!nexus_v1_saturn_mana_recover(19, 20, 1, &mana) || mana != 20)
                return 1;
        }
    }
    puts("PASS: captured Saturn stamina cost and recovery writes");
    return 0;
}
