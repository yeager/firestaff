#include "theron_v1_map_chain_step.h"

#include <assert.h>
#include <stdint.h>

int main(void) {
    Theron_V1_MapChainAddress a;
    Theron_V1_MapChainStep s = theron_v1_map_chain_step(0x0401);
    assert(s.kind == THERON_MAP_CHAIN_NEXT && s.type == 1 && s.index == 1);
    assert(s.stride_table == 0x69e4 && s.base_low_table == 0x69f4);
    assert(s.base_high_table == 0x6a04 && s.bank_table == 0x6a14);
    assert(theron_v1_map_chain_address(0x0401, 6, 0x75b7, 0x0c, 0x68, &a));
    assert(a.next_low == 0x75bd && a.next_high == 0x75be && a.mpr3 == 0x74);
    s = theron_v1_map_chain_step(0x0c05);
    assert(s.kind == THERON_MAP_CHAIN_ATTRIBUTE_NEXT && s.type == 3 && s.index == 5);
    assert(theron_v1_map_chain_address(0x0c05, 8, 0x7793, 0x0c, 0x68, &a));
    assert(a.next_low == 0x77bb && a.attribute == 0x77c0);
    assert(theron_v1_map_chain_step(0xfffe).kind == THERON_MAP_CHAIN_END);
    assert(!theron_v1_map_chain_address(0xfffe, 0, 0, 0, 0, &a));
    for (unsigned h = 0; h <= UINT16_MAX; ++h) {
        s = theron_v1_map_chain_step((uint16_t)h);
        unsigned type = (h >> 10) & 15u;
        unsigned index = h & 1023u;
        assert(s.type == type && s.index == index);
        if (h == 0xfffeu) {
            assert(s.kind == THERON_MAP_CHAIN_END);
        } else if (type >= 4u) {
            assert(s.kind == THERON_MAP_CHAIN_OTHER_TYPE);
            assert(!theron_v1_map_chain_address((uint16_t)h, 255, 65535, 255, 1, &a));
        } else {
            assert(s.kind == (type == 3u ? THERON_MAP_CHAIN_ATTRIBUTE_NEXT :
                                          THERON_MAP_CHAIN_NEXT));
            assert(theron_v1_map_chain_address((uint16_t)h, 255, 65535, 255, 1, &a));
            assert(a.next_low == (uint16_t)(65535u + index * 255u));
            assert(a.next_high == (uint16_t)(a.next_low + 1u));
            assert(a.attribute == (uint16_t)(a.next_low + 5u));
            assert(a.mpr3 == 0);
        }
    }
    assert(!theron_v1_map_chain_address(0, 0, 0, 0, 0, 0));
    return 0;
}
