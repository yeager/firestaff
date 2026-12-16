#include "theron_v1_body_armor_average_source.h"

bool theron_v1_source_body_armor_average(
    uint8_t mask, const uint8_t defenses[THERON_V1_ARMOR_PART_COUNT],
    uint8_t *average) {
    unsigned int sum = 0u, count = 0u;

    if (!average) return false;
    /* $D206-$D233 examines bits 0..5 in ascending order. Each selected
     * defense contributes an unsigned byte and increments the count.
     * $D235 skips division when count is zero. $5A74 returns the quotient
     * in X, which $D240 retains as the average. At most 6 * 100 = 600. */
    for (unsigned int part = 0u; part < THERON_V1_ARMOR_PART_COUNT; ++part) {
        if (!(mask & (1u << part))) continue;
        if (!defenses || defenses[part] > 100u) return false;
        sum += defenses[part];
        ++count;
    }
    *average = (uint8_t)(count ? sum / count : 0u);
    return true;
}
