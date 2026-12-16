#include "theron_v1_map_bit4_lookup.h"

#include <assert.h>
#include <stdint.h>

int main(void) {
    unsigned byte, x;
    for (byte = 0; byte < 256; ++byte) {
        for (x = 0; x < 256; ++x) {
            Theron_V1_MapBit4Lookup r =
                theron_v1_map_bit4_lookup((uint8_t)byte, (uint8_t)x,
                                          0xf8, 0xfff0);
            assert(r.lookup == ((byte & 0x10u) != 0));
            if (r.lookup) {
                unsigned y = (2u * x) & 255u;
                assert(r.mpr3 == 4);
                assert(r.first_y == y);
                assert(r.first_address == ((0xfff0u + y) & 65535u));
                assert(r.second_address ==
                       ((0xfff0u + ((y + 1u) & 255u)) & 65535u));
            } else {
                assert(r.mpr3 == 0 && r.first_y == 0);
                assert(r.first_address == 0 && r.second_address == 0);
            }
        }
    }
    return 0;
}
