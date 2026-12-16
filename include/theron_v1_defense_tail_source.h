#ifndef THERON_V1_DEFENSE_TAIL_SOURCE_H
#define THERON_V1_DEFENSE_TAIL_SOURCE_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t initial;       /* $B5/$B6 at $D48A */
    uint16_t part_word;     /* $29A7/$29AB + slot */
    uint16_t global_word;   /* $2D88/$2D89 */
    uint8_t part_byte;      /* $29C7 + slot */
    uint8_t shield_bonus;   /* resolved optional $D4CF addition, or zero */
    uint8_t part;           /* $B9, 0..5 */
    uint8_t wounds;         /* $2973 + slot */
    uint8_t half_flag;      /* $2DFA */
    uint8_t wound_random;   /* $4661 result if a draw is required */
} Theron_V1_DefenseTailInput;

typedef struct {
    uint8_t defense;
    bool wound_draw_required;
    uint8_t wound_scratch;  /* $8A write when required, otherwise zero */
} Theron_V1_DefenseTailResult;

/* Check before obtaining the source RNG byte. An invalid part returns false. */
bool theron_v1_source_defense_wound_draw_required(uint8_t part, uint8_t wounds);

/* Candidate $D48A-$D512 (US $D49D-$D525). Caller resolves the earlier
 * equipment/stat contributions, draws RNG in source order, and supplies the
 * wound draw only if required. This function never advances RNG or the world.
 * Returns false for a null pointer or invalid part. */
bool theron_v1_source_defense_tail(const Theron_V1_DefenseTailInput *input,
                                   Theron_V1_DefenseTailResult *result);

#endif
