#include "theron_v1_bitmap_chain.h"
#include "theron_v1_bitmap_iterator.h"
#include "theron_v1_bitmap_setup.h"

static bool valid(const TheronV1BitmapBlockBus *bus)
{
    return bus && bus->read && bus->write;
}
static uint8_t zp(const TheronV1BitmapBlockBus *bus, unsigned a)
{
    return bus->read(bus->context,(uint16_t)(0x2000u|a));
}
static void put(const TheronV1BitmapBlockBus *bus, unsigned a, uint8_t v)
{
    bus->write(bus->context,(uint16_t)(0x2000u|a),v);
}
static uint16_t pointer(const TheronV1BitmapBlockBus *bus)
{
    return (uint16_t)(zp(bus,1)|((unsigned)zp(bus,2)<<8u));
}
static uint8_t record(const TheronV1BitmapBlockBus *bus, uint16_t ret, unsigned n)
{
    return bus->read(bus->context,(uint16_t)(ret+n));
}

bool theron_v1_bitmap_chain_start(const TheronV1BitmapBlockBus *bus,
    uint16_t caller_return, bool us, bool decimal_mode, TheronV1BitmapChain *out)
{
    if (!valid(bus) || !out || decimal_mode) return false;
    TheronV1BitmapChain state={caller_return,0,us,false,true};
    (void)theron_v1_bitmap_iterator_save(bus,us);
    /* $5981: save its return-to address, retain old $01/$02, then
     * replace it with the outer JSR return address. */
    uint16_t jump=us ? 0xb9adu : 0xb92au;
    put(bus,3,(uint8_t)jump); put(bus,4,(uint8_t)(jump>>8u));
    state.saved_pointer=pointer(bus);
    put(bus,1,(uint8_t)caller_return); put(bus,2,(uint8_t)(caller_return>>8u));
    uint8_t flags=record(bus,caller_return,1), column=record(bus,caller_return,2);
    put(bus,0xb7,flags); put(bus,0xbb,column);
    put(bus,0xba,record(bus,caller_return,3));
    uint8_t width=record(bus,caller_return,4);
    if (width) {
        put(bus,0xb9,width);
        uint8_t height=record(bus,caller_return,5);
        if (height) {
            put(bus,0xb8,height);
            (void)theron_v1_bitmap_setup(bus,us,false);
            (void)theron_v1_bitmap_iterator_row_start(bus);
            state.has_tiles=true;
        }
    }
    *out=state;
    return true;
}

bool theron_v1_bitmap_chain_finish(const TheronV1BitmapBlockBus *bus,
    TheronV1BitmapChain *state, uint16_t *next_pc, uint8_t *accumulator)
{
    if (!valid(bus) || !state || !state->pending || !next_pc || !accumulator)
        return false;
    (void)theron_v1_bitmap_iterator_finish(bus,state->us,accumulator);
    /* $59A3 adds six to the live $01/$02, using $02 as the carry
     * temporary, and restores the pointer from the saved stack bytes. */
    uint16_t p=pointer(bus);
    unsigned lo=(p&255u)+6u;
    put(bus,3,(uint8_t)lo);
    uint8_t hi=(uint8_t)(p>>8u);
    if (lo>255u) { hi=(uint8_t)(hi+1u); put(bus,2,hi); }
    put(bus,4,hi);
    put(bus,1,(uint8_t)state->saved_pointer);
    put(bus,2,(uint8_t)(state->saved_pointer>>8u));
    *next_pc=(uint16_t)(((unsigned)hi<<8u)|(uint8_t)lo);
    state->pending=false;
    return true;
}
