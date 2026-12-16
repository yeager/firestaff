#include "theron_v1_pending_slot_source.h"

#include <assert.h>
#include <stdio.h>

int main(void) {
    static const uint16_t values[] = {0u, 1u, 255u, 256u, 32768u, 65535u};
    assert(theron_v1_source_pending_slot_step(NULL) == THERON_V1_DAMAGE_NONE);
    for (unsigned int wounds = 0; wounds < 256u; ++wounds) {
        for (unsigned int pending = 0; pending < 256u; ++pending) {
            Theron_V1_PendingSlot slot = {42u, 0u, (uint8_t)wounds, (uint8_t)pending};
            assert(theron_v1_source_pending_slot_step(&slot) == THERON_V1_DAMAGE_NONE);
            assert(slot.wounds == (wounds | pending) && slot.pending_wounds == 0u);
            assert(slot.hp == 42u && slot.pending_damage == 0u);
        }
    }
    for (unsigned int i = 0; i < sizeof(values) / sizeof(values[0]); ++i) {
        for (unsigned int j = 0; j < sizeof(values) / sizeof(values[0]); ++j) {
            uint16_t hp = values[i], damage = values[j];
            Theron_V1_PendingSlot slot = {hp, damage, 0x12u, 0x81u};
            Theron_V1_DamageConsumeAction expected =
                !damage ? THERON_V1_DAMAGE_NONE :
                !hp ? THERON_V1_DAMAGE_ALREADY_DEAD :
                damage >= hp ? THERON_V1_DAMAGE_DISPATCH_DEATH :
                THERON_V1_DAMAGE_SURVIVED;
            assert(theron_v1_source_pending_slot_step(&slot) == expected);
            assert(slot.wounds == 0x93u && slot.pending_wounds == 0u);
            assert(slot.pending_damage == 0u);
            assert(slot.hp == (expected == THERON_V1_DAMAGE_SURVIVED ? hp - damage : hp));
        }
    }
    puts("PASS: theron_v1_pending_slot_source");
    return 0;
}
