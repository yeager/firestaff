#include "nexus_v1_saturn_stats.h"

#include <limits.h>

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
