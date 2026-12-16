#include "theron_v1_pending_damage_source.h"

uint16_t theron_v1_source_pending_damage_add(uint16_t pending, uint16_t damage) {
    /* $D30A tests the sign of the high byte before $D312 adds with carry.
     * $D322 discards carry beyond the high byte. */
    if (damage & 0x8000u) damage = 0u;
    return (uint16_t)((uint32_t)pending + damage);
}

Theron_V1_DamageConsumption theron_v1_source_pending_damage_consume(
    uint16_t pending, uint16_t hp) {
    Theron_V1_DamageConsumption result = {hp, THERON_V1_DAMAGE_NONE};

    if (!pending) return result;
    /* $D5F3-$D5F7 clears pending before checking current HP. */
    if (!hp) {
        result.action = THERON_V1_DAMAGE_ALREADY_DEAD;
    } else if (pending >= hp) {
        /* $D615-$D61B calls $D420 on borrow or a zero difference. */
        result.action = THERON_V1_DAMAGE_DISPATCH_DEATH;
    } else {
        result.hp = (uint16_t)(hp - pending);
        result.action = THERON_V1_DAMAGE_SURVIVED;
    }
    return result;
}
