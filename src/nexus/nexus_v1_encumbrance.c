
#include "nexus_v1_encumbrance.h"
#include <limits.h>
#include <stdint.h>

/* DM.BIN 0x02A7FA: movement tick computation.
 * Real formula: tick = (RNG & 0xF) + champion[94] + weight_adjustment + skill_bonus
 * Three-tier weight_adjustment against threshold = max_load/16.
 * Caller clamps to [2, 31]. Without RNG/champion[94]/skill, use load-ratio. */
int nexus_v1_encumbrance_move_ticks(const Nexus_V1_Champion *champion) {
    int64_t ratio, ticks;
    if (!champion) return 8;
    if (champion->max_load <= 0) return 8;

    ratio = ((int64_t)champion->load * 100) / champion->max_load;
    ticks = NEXUS_MIN_MOVE_TICKS + (ratio * (NEXUS_MAX_MOVE_TICKS - NEXUS_MIN_MOVE_TICKS)) / 150;

    if (ticks < NEXUS_MIN_MOVE_TICKS) ticks = NEXUS_MIN_MOVE_TICKS;
    if (ticks > NEXUS_MAX_MOVE_TICKS) ticks = NEXUS_MAX_MOVE_TICKS;
    return (int)ticks;
}

/* DM.BIN 0x02A93A: tiered stamina cost.
 * Light (load*8 <= max*5, i.e. <62.5%): 2
 * Medium (load*8 > max*5): 3
 * Overloaded: (excess*4)/max + 4 */
int nexus_v1_encumbrance_stamina_cost(const Nexus_V1_Champion *champion) {
    if (!champion) return NEXUS_STAMINA_COST_LIGHT;
    if (champion->max_load <= 0) return NEXUS_STAMINA_COST_LIGHT;
    if (champion->load > champion->max_load) {
        int64_t excess = (int64_t)champion->load - champion->max_load;
        int64_t cost = (excess * 4) / champion->max_load + 4;
        return cost > INT_MAX ? INT_MAX : (int)cost;
    }
    if ((int64_t)champion->load * 8 > (int64_t)champion->max_load * 5)
        return NEXUS_STAMINA_COST_MEDIUM;
    return NEXUS_STAMINA_COST_LIGHT;
}

int nexus_v1_encumbrance_overloaded(const Nexus_V1_Champion *champion) {
    if (!champion) return 0;
    return champion->load > champion->max_load;
}

int nexus_v1_encumbrance_ratio(const Nexus_V1_Champion *champion) {
    if (!champion || champion->max_load <= 0) return 0;
    int64_t ratio = ((int64_t)champion->load * 100) / champion->max_load;
    if (ratio > INT_MAX) return INT_MAX;
    if (ratio < INT_MIN) return INT_MIN;
    return (int)ratio;
}

void nexus_v1_encumbrance_recalc_max_load(Nexus_V1_Champion *champion) {
    if (!champion) return;

    /* Keep this public encumbrance API on the same source-locked path as
     * champion initialization and save/load.  The former local formula
     * omitted low-stamina scaling, used different wound penalties, and did
     * not apply DM.BIN's ten-unit rounding, so callers could disagree about
     * whether the same champion was overloaded. */
    champion->max_load = nexus_champion_get_maximum_load(champion);
}
