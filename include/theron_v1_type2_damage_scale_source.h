#ifndef THERON_V1_TYPE2_DAMAGE_SCALE_SOURCE_H
#define THERON_V1_TYPE2_DAMAGE_SCALE_SOURCE_H

#include <stdint.h>

/* Candidate $D28E-$D2AD type-2 scaling for the pit's rolled damage.
 * Armor is the already averaged, source-capped defense. Returns zero for
 * inputs outside the supported ranges. Does not calculate armor or wounds. */
uint16_t theron_v1_source_type2_damage_scale(uint16_t base, uint8_t armor);

#endif
