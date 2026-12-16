#include "theron_v1_map_chain_step.h"

Theron_V1_MapChainStep theron_v1_map_chain_step(uint16_t handle) {
    Theron_V1_MapChainStep step = {0};
    /* JP $568D-$56AC tests $FFFE, then ($37 & $3C) >> 2.
     * $5142 uses that type to select four tables. */
    step.type = (uint8_t)((handle >> 10) & 15u);
    step.index = (uint16_t)(handle & 0x03ffu);
    if (handle == 0xfffeu) {
        step.kind = THERON_MAP_CHAIN_END;
    } else if (step.type >= 4u) {
        step.kind = THERON_MAP_CHAIN_OTHER_TYPE;
    } else {
        step.kind = step.type == 3u ? THERON_MAP_CHAIN_ATTRIBUTE_NEXT :
                                      THERON_MAP_CHAIN_NEXT;
        step.stride_table = (uint16_t)(0x69e3u + step.type);
        step.base_low_table = (uint16_t)(0x69f3u + step.type);
        step.base_high_table = (uint16_t)(0x6a03u + step.type);
        step.bank_table = (uint16_t)(0x6a13u + step.type);
    }
    return step;
}

bool theron_v1_map_chain_address(uint16_t handle, uint8_t stride,
                                 uint16_t base, uint8_t bank,
                                 uint8_t page1_zero,
                                 Theron_V1_MapChainAddress *out) {
    Theron_V1_MapChainStep step = theron_v1_map_chain_step(handle);
    if (!out || (step.kind != THERON_MAP_CHAIN_NEXT &&
                 step.kind != THERON_MAP_CHAIN_ATTRIBUTE_NEXT))
        return false;
    /* $5142 multiplies the ten-bit index by the stride with $59B9,
     * adds the base, then maps bank + Page1 $00 through $44E7.
     * $5179 reads the next handle at offsets 0/1. $51A2 reads byte 5
     * for type 3 before that step. */
    out->next_low = (uint16_t)(base + (uint32_t)step.index * stride);
    out->next_high = (uint16_t)(out->next_low + 1u);
    out->attribute = (uint16_t)(out->next_low + 5u);
    out->mpr3 = (uint8_t)(bank + page1_zero);
    return true;
}
