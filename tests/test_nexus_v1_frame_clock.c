#include "nexus_v1_frame_clock.h"

#include <stdio.h>

int main(void)
{
    Nexus_V1_FrameClock clock = {0};
    static const int speeds[] = {50, 100, 125, 400};
    size_t i;
    for (i = 0; i < sizeof(speeds) / sizeof(speeds[0]); ++i) {
        unsigned long long elapsed = 0;
        unsigned frame;
        nexus_v1_frame_clock_set_speed(&clock, speeds[i]);
        for (frame = 1; frame <= 216000U; ++frame) {
            uint32_t interval = nexus_v1_frame_clock_interval(&clock);
            unsigned long long numerator = (unsigned long long)frame * 100000U;
            if (!interval || interval != nexus_v1_frame_clock_interval(&clock)) return 1;
            elapsed += interval;
            nexus_v1_frame_clock_consume(&clock);
            if (elapsed != numerator / (60U * (unsigned)speeds[i])) return 1;
        }
    }
    nexus_v1_frame_clock_set_speed(&clock, 100);
    if (nexus_v1_frame_clock_interval(&clock) != 16U) return 1;
    nexus_v1_frame_clock_consume(&clock);
    if (nexus_v1_frame_clock_interval(&clock) != 17U) return 1;
    nexus_v1_frame_clock_set_speed(&clock, 0);
    if (nexus_v1_frame_clock_interval(&clock) != 17U) return 1;
    nexus_v1_frame_clock_set_speed(&clock, 500);
    if (nexus_v1_frame_clock_interval(&clock) != 4U) return 1;
    puts("PASS: Nexus frame clock retains fractional milliseconds");
    return 0;
}
