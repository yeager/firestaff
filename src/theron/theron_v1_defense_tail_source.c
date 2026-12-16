#include "theron_v1_defense_tail_source.h"

bool theron_v1_source_defense_wound_draw_required(uint8_t part, uint8_t wounds) {
    return part < 6u && (wounds & (1u << part)) != 0u;
}

bool theron_v1_source_defense_tail(const Theron_V1_DefenseTailInput *input,
                                   Theron_V1_DefenseTailResult *result) {
    uint16_t value;
    Theron_V1_DefenseTailResult out;

    if (!input || !result || input->part >= 6u) return false;
    /* $D48A-$D4D6 adds the split words and bytes, discarding carry
     * beyond the high byte. The optional shield value is already resolved. */
    value = (uint16_t)((uint32_t)input->initial + input->part_word +
                       input->global_word + input->part_byte + input->shield_bonus);
    out.wound_draw_required =
        theron_v1_source_defense_wound_draw_required(input->part, input->wounds);
    out.wound_scratch = 0u;
    if (out.wound_draw_required) {
        /* $D4E2 consumes $4661 and writes $8A. The actual $D4EC-$D4F1
         * instructions subtract $B5 from itself, clearing the low byte.
         * The carry is set, so $D4F5 does not decrement the high byte. */
        out.wound_scratch = (uint8_t)((input->wound_random & 3u) + 8u);
        value &= 0xff00u;
    }
    if (input->half_flag) value >>= 1u;
    out.defense = (uint8_t)(value > 100u ? 100u : value);
    *result = out;
    return true;
}
