#include "theron_v1_bitmap_mapped_bus.h"

#include <stddef.h>

static uint8_t mapped_read(void *context, uint16_t address)
{
    TheronV1BitmapMappedBus *state = context;
    return state->read(state->context,state->mpr[address >> 13],address & 0x1fffu);
}

static void mapped_write(void *context, uint16_t address, uint8_t value)
{
    TheronV1BitmapMappedBus *state = context;
    state->write(state->context,state->mpr[address >> 13],address & 0x1fffu,value);
}

static void mapped_mpr5(void *context, uint8_t bank)
{
    TheronV1BitmapMappedBus *state = context;
    state->mpr[5] = bank;
}

bool theron_v1_bitmap_mapped_bus(TheronV1BitmapMappedBus *state, uint8_t mpr[8],
    void *context, TheronV1BitmapPhysicalRead read, TheronV1BitmapPhysicalWrite write,
    TheronV1BitmapBlockBus *out)
{
    if (!state || !mpr || !read || !write || !out) return false;
    state->mpr = mpr;
    state->context = context;
    state->read = read;
    state->write = write;
    out->context = state;
    out->read = mapped_read;
    out->write = mapped_write;
    out->map_mpr5 = mapped_mpr5;
    return true;
}
