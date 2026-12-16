#include "theron_v1_pending_slot_source.h"

Theron_V1_DamageConsumeAction theron_v1_source_pending_slot_step(
    Theron_V1_PendingSlot *slot) {
    Theron_V1_DamageConsumption result;
    if (!slot) return THERON_V1_DAMAGE_NONE;
    /* $D5D4-$D5E4 merges pending wounds before testing damage. */
    slot->wounds = (uint8_t)(slot->wounds | slot->pending_wounds);
    slot->pending_wounds = 0u;
    result = theron_v1_source_pending_damage_consume(slot->pending_damage, slot->hp);
    slot->pending_damage = 0u;
    if (result.action == THERON_V1_DAMAGE_SURVIVED) slot->hp = result.hp;
    return result.action;
}
