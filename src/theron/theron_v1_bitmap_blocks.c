#include "theron_v1_bitmap_blocks.h"
#include "theron_v1_bitmap_block_source.h"

#include <stddef.h>

static bool read_pointer(void *context, uint16_t address, uint8_t *value) {
    const TheronV1BitmapBlockBus *bus = context;
    *value = bus->read(bus->context,address);
    return true;
}

bool theron_v1_bitmap_blocks(const TheronV1BitmapBlockBus *bus,
    uint16_t base, uint8_t y, uint8_t flags, uint8_t bank_base,
    uint8_t control, TheronV1BitmapBlocksResult *result) {
    static const uint8_t masks[] = {0x10,0x01,0x02,0x04,0x08};
    static const uint16_t destinations[] = {0x2082,0x2062,0x206a,0x2072,0x207a};
    TheronV1BitmapBlocksResult state = {y,flags,0};
    if (!bus || !bus->read || !bus->write || !bus->map_mpr5 || !result)
        return false;
    for (unsigned i = 0; i < sizeof(masks); ++i) {
        TheronV1BitmapBlockSource source;
        if (!(control & masks[i])) continue;
        if (!theron_v1_bitmap_block_source(base,state.next_y,state.shifted_flags,
                bank_base,read_pointer,(void *)bus,&source)) return false;
        if (source.switch_mpr5) bus->map_mpr5(bus->context,source.mpr5_bank);
        for (unsigned byte = 0; byte < 8; ++byte) {
            uint8_t value = bus->read(bus->context,
                                      (uint16_t)(source.source_address + byte));
            bus->write(bus->context,(uint16_t)(destinations[i] + byte),value);
        }
        state.next_y = source.next_y;
        state.shifted_flags = source.shifted_flags;
        ++state.blocks_written;
    }
    *result = state;
    return true;
}
