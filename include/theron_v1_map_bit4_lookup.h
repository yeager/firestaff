#ifndef THERON_V1_MAP_BIT4_LOOKUP_H
#define THERON_V1_MAP_BIT4_LOOKUP_H

#include <stdbool.h>
#include <stdint.h>

/* Inputs and bus addresses at the $4FD4-$4FEC source boundary. */
typedef struct Theron_V1_MapBit4Lookup {
    bool lookup;
    uint8_t mpr3;
    uint8_t first_y;
    uint16_t first_address;
    uint16_t second_address;
} Theron_V1_MapBit4Lookup;

/* Requires binary CPU arithmetic (D clear) at $44EA. A clear bit returns no
 * lookup. Address fields are meaningful only when lookup is true. The caller
 * owns memory reads and the subsequent $50C7 call. */
Theron_V1_MapBit4Lookup theron_v1_map_bit4_lookup(uint8_t map_byte,
                                                 uint8_t x,
                                                 uint8_t page1_zero,
                                                 uint16_t page1_ptr34);

#endif
