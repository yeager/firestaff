#include "nexus_v1_saturn_stats.h"

#include <limits.h>

int nexus_v1_saturn_stat_clock_step(Nexus_V1_SaturnStatClock *clock,
    int32_t delta, int *event, int32_t *phase_argument)
{
    Nexus_V1_SaturnStatClock next;
    int fired = 0;
    int32_t argument = 0;
    if (!clock || !event || !phase_argument || delta < 0 || delta > 8 ||
        clock->accumulator < 0 || clock->accumulator >= 128 ||
        clock->countdown < 1 || clock->countdown > 8) return 0;
    next = *clock;
    next.accumulator += delta;
    if (next.accumulator >= 128) {
        next.accumulator -= 128;
        next.countdown -= delta;
        if (next.countdown <= 0) {
            next.countdown += 8;
            ++next.phase;
            fired = 1;
            /* 06036936..0603694a permutes the low three phase bits. */
            argument = (int32_t)((((next.phase & 4U) >> 2) +
                ((next.phase & 1U) << 2) + (next.phase & 2U)) * 16U);
        }
    }
    *clock = next;
    *event = fired;
    *phase_argument = argument;
    return 1;
}

int nexus_v1_saturn_stamina_step(int32_t stamina, int32_t maximum,
    int32_t cost, int16_t modifier, Nexus_V1_SaturnStaminaResult *output)
{
    Nexus_V1_SaturnStaminaResult result = {0};
    int32_t scaled = cost;
    int64_t next;
    if (!output || stamina < 0 || maximum < 0) return 0;
    /* 06036102..0603614c scales positive costs and applies the two
     * source modifier branches. Negative costs replenish stamina. */
    if (scaled > 0) scaled = (scaled >> 2) + 1;
    if (modifier == 49 && scaled > 0) {
        scaled >>= 1;
        if (!scaled) { result.stamina = stamina; *output = result; return 1; }
    } else if (modifier == 25 && scaled > 0) {
        scaled *= 2;
    }
    next = (int64_t)stamina - scaled;
    if (next < INT32_MIN || next > INT32_MAX) return 0;
    result.wrote_stamina = 1;
    result.written_stamina = (int32_t)next;
    if (next <= 0) {
        result.exhausted = 1;
        result.pending_damage = (int32_t)((-next) >> 1);
        result.stamina = 0;
    } else {
        result.stamina = next > maximum ? maximum : (int32_t)next;
    }
    result.update_flags = 1;
    *output = result;
    return 1;
}

int nexus_v1_saturn_mana_recover(int32_t mana, int32_t maximum,
    int32_t recovery, int32_t *output)
{
    int64_t capacity, next;
    if (!output || mana < 0 || maximum < mana || recovery < 0) return 0;
    capacity = (int64_t)maximum - mana;
    next = (int64_t)mana + (recovery < capacity ? recovery : capacity);
    if (next > INT32_MAX) return 0;
    *output = (int32_t)next;
    return 1;
}
