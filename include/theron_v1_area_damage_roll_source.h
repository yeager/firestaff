#ifndef THERON_V1_AREA_DAMAGE_ROLL_SOURCE_H
#define THERON_V1_AREA_DAMAGE_ROLL_SOURCE_H

#include "theron_v1_rng_source.h"

/* Candidate $D352 area-attack amount before per-champion defenses.
 * A zero base returns zero without advancing the source RNG. A null state
 * also returns zero. This does not apply damage or select attack targets. */
uint16_t theron_v1_source_area_damage_roll(
    Theron_V1_RngState *state, uint8_t base);

#endif
