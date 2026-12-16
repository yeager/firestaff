#ifndef THERON_V1_BODY_ARMOR_AVERAGE_SOURCE_H
#define THERON_V1_BODY_ARMOR_AVERAGE_SOURCE_H

#include <stdbool.h>
#include <stdint.h>

enum { THERON_V1_ARMOR_PART_COUNT = 6 };

/* Candidate $D1F8-$D240 for nonzero attack types. Only the low six mask
 * bits select parts. Defenses must already have been computed in ascending
 * part order by the caller. Selected values must be 0..100. A zero mask
 * produces zero. Returns false for invalid selected data or a null output. */
bool theron_v1_source_body_armor_average(
    uint8_t mask, const uint8_t defenses[THERON_V1_ARMOR_PART_COUNT],
    uint8_t *average);

#endif
