#include "theron_v1_bitmap_buffer_mutation.h"

#include <stddef.h>

static uint8_t zp(const TheronV1BitmapBlockBus *bus, unsigned address)
{
    return bus->read(bus->context,(uint16_t)(0x2000u | (address & 255u)));
}

bool theron_v1_bitmap_buffer_mutate(const TheronV1BitmapBlockBus *bus)
{
    static const unsigned plane_base[4] = {0x62,0x63,0x72,0x73};
    unsigned first, end, sum;
    if (!bus || !bus->read || !bus->write) return false;
    first = zp(bus,0xba);
    sum = (uint8_t)(zp(bus,0xb8) + first);
    end = sum < 9u ? sum : 8u;
    if (first >= 8u || end <= first) return false;
    for (unsigned row = first; row < end; ++row) {
        for (unsigned plane = 0; plane < 4; ++plane) {
            unsigned address = plane_base[plane] + 2u * row;
            uint8_t value = zp(bus,address);
            value &= zp(bus,0xa8);
            if (zp(bus,0xb7) & (1u << plane)) value |= zp(bus,0xa9);
            bus->write(bus->context,(uint16_t)(0x2000u | address),value);
        }
    }
    return true;
}
