#ifndef THERON_V1_PENDING_SLOT_SOURCE_H
#define THERON_V1_PENDING_SLOT_SOURCE_H

#include "theron_v1_pending_damage_source.h"

/* Logical slot values from the split-byte arrays used by $D5CD. */
typedef struct {
    uint16_t hp;
    uint16_t pending_damage;
    uint8_t wounds;
    uint8_t pending_wounds;
} Theron_V1_PendingSlot;

/* Process one valid slot in source order. Wounds are merged and cleared
 * even when damage is zero. Pending damage is cleared before a possible
 * death dispatch. The caller must dispatch death before advancing the loop.
 * Sound, UI and other effects after a surviving hit remain caller-owned. */
Theron_V1_DamageConsumeAction theron_v1_source_pending_slot_step(
    Theron_V1_PendingSlot *slot);

#endif
