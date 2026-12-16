#include "theron_v1_map_bit4_lookup.h"

Theron_V1_MapBit4Lookup theron_v1_map_bit4_lookup(uint8_t map_byte,
                                                 uint8_t x,
                                                 uint8_t page1_zero,
                                                 uint16_t page1_ptr34) {
    Theron_V1_MapBit4Lookup result = {0};
    /* JP Track 02 $4FD4: AND #$10; BNE $4FDF. The clear path
     * loads X/Y with $FF and returns. $4FDF calls $44E7 with A=$0C.
     * $4FE4-$4FEC shifts X into Y, then reads ($34),Y twice.
     * See theron-jp-map-bit4-lookup-20261216.md. */
    if (!(map_byte & 0x10u))
        return result;

    result.lookup = true;
    result.mpr3 = (uint8_t)(page1_zero + 0x0cu);
    result.first_y = (uint8_t)(x << 1);
    result.first_address = (uint16_t)(page1_ptr34 + result.first_y);
    result.second_address =
        (uint16_t)(page1_ptr34 + (uint8_t)(result.first_y + 1u));
    return result;
}
