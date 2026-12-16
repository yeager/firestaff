#include "theron_v1_bitmap_iterator.h"
#include "theron_v1_bitmap_upload_transaction.h"

#include <stddef.h>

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

bool theron_v1_bitmap_iterator_row_start(const TheronV1BitmapBlockBus *bus)
{
    if (!valid(bus)) return false;
    put(bus,0xa7,0);
    put(bus,0xb1,zp(bus,0xbb));
    put(bus,0xad,zp(bus,0xb9));
    put(bus,0xb4,zp(bus,0xaa));
    put(bus,0xb5,zp(bus,0xab));
    return true;
}

bool theron_v1_bitmap_iterator_tile(Theron_V1_VdcDevice *device,
    const TheronV1BitmapBlockBus *bus, bool decimal_mode,
    TheronV1BitmapIteratorAction *action)
{
    if (!device || !valid(bus) || !action || decimal_mode) return false;
    uint8_t b1=zp(bus,0xb1), ba=zp(bus,0xba);
    if (b1 > 7 || ba > 7) return false;
    uint8_t width=zp(bus,0xad), height=zp(bus,0xb8);
    /* CLC/ADC followed by SEC/SBC operates on the wrapped byte. */
    uint8_t x=(uint8_t)(width+b1), y=(uint8_t)(height+ba);
    if (!theron_v1_bitmap_upload_transaction(device,bus,false)) return false;
    if (x > 8u) {
        put(bus,0xad,(uint8_t)(x-8u));
        put(bus,0xb1,0);
        uint16_t dest=(uint16_t)(zp(bus,0xb4)|((unsigned)zp(bus,0xb5)<<8u));
        uint16_t next=(uint16_t)(dest+16u);
        put(bus,0xb4,(uint8_t)next);
        if ((dest>>8u) != (next>>8u)) put(bus,0xb5,(uint8_t)(next>>8u));
        *action=THERON_BITMAP_NEXT_COLUMN;
    } else if (y > 8u) {
        put(bus,0xb8,(uint8_t)(y-8u));
        put(bus,0xba,0);
        uint16_t base=(uint16_t)(zp(bus,0xaa)|((unsigned)zp(bus,0xab)<<8u));
        uint16_t delta=(uint16_t)(zp(bus,0xb2)|((unsigned)zp(bus,0xb3)<<8u));
        uint16_t next=(uint16_t)(base+delta);
        put(bus,0xaa,(uint8_t)next); put(bus,0xab,(uint8_t)(next>>8u));
        (void)theron_v1_bitmap_iterator_row_start(bus);
        *action=THERON_BITMAP_NEXT_ROW;
    } else {
        *action=THERON_BITMAP_ITERATION_DONE;
    }
    return true;
}

bool theron_v1_bitmap_iterator_save(const TheronV1BitmapBlockBus *bus, bool us)
{
    if (!valid(bus)) return false;
    for (unsigned i=0; i<21u; ++i) {
        uint8_t value=zp(bus,0xa7u+i);
        bus->write(bus->context,(uint16_t)((us ? 0x2f09u : 0x2f2cu)+i),value);
    }
    return true;
}

bool theron_v1_bitmap_iterator_finish(const TheronV1BitmapBlockBus *bus,
    bool us, uint8_t *accumulator)
{
    if (!valid(bus) || !accumulator) return false;
    for (unsigned i=0; i<21u; ++i)
        put(bus,0xa7u+i,bus->read(bus->context,(uint16_t)((us ? 0x2f09u : 0x2f2cu)+i)));
    *accumulator=6;
    return true;
}
