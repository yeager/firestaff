#ifndef THERON_V1_PENDING_DAMAGE_SOURCE_H
#define THERON_V1_PENDING_DAMAGE_SOURCE_H

#include <stdint.h>

typedef enum {
    THERON_V1_DAMAGE_NONE,
    THERON_V1_DAMAGE_ALREADY_DEAD,
    THERON_V1_DAMAGE_SURVIVED,
    THERON_V1_DAMAGE_DISPATCH_DEATH
} Theron_V1_DamageConsumeAction;

typedef struct {
    uint16_t hp;
    Theron_V1_DamageConsumeAction action;
} Theron_V1_DamageConsumption;

/* Candidate $D30A-$D32E arithmetic. Negative signed damage is treated as
 * zero, and the 16-bit pending sum wraps. No world or slot access occurs. */
uint16_t theron_v1_source_pending_damage_add(uint16_t pending, uint16_t damage);

/* Candidate $D5EF-$D621 decision. The caller clears pending damage before
 * dispatching death. HP is unchanged in the death case until $D420 runs. */
Theron_V1_DamageConsumption theron_v1_source_pending_damage_consume(
    uint16_t pending, uint16_t hp);

#endif
