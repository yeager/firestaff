#include "theron_v1_bitmap_setup.h"

static bool valid(const TheronV1BitmapBlockBus *bus, bool decimal_mode)
{
    return bus && bus->read && bus->write && !decimal_mode;
}

static uint8_t zp(const TheronV1BitmapBlockBus *bus, unsigned a)
{
    return bus->read(bus->context,(uint16_t)(0x2000u|a));
}

static void put(const TheronV1BitmapBlockBus *bus, unsigned a, uint8_t value)
{
    bus->write(bus->context,(uint16_t)(0x2000u|a),value);
}

static void add_row(const TheronV1BitmapBlockBus *bus)
{
    unsigned lo=(unsigned)zp(bus,0xaa)+zp(bus,0xb2);
    put(bus,0xaa,(uint8_t)lo);
    put(bus,0xab,(uint8_t)(zp(bus,0xab)+zp(bus,0xb3)+(lo>>8u)));
}

static void add_column(const TheronV1BitmapBlockBus *bus)
{
    unsigned lo=(unsigned)zp(bus,0xb4)+16u;
    put(bus,0xb4,(uint8_t)lo);
    if (lo>255u) put(bus,0xb5,(uint8_t)(zp(bus,0xb5)+1u));
}

static void copy_pair(const TheronV1BitmapBlockBus *bus, unsigned from, unsigned to)
{
    put(bus,to,zp(bus,from));
    put(bus,to+1u,zp(bus,from+1u));
}

bool theron_v1_bitmap_setup_parameters(const TheronV1BitmapBlockBus *bus,
    bool us, bool decimal_mode)
{
    if (!valid(bus,decimal_mode)) return false;
    uint8_t index=(uint8_t)(zp(bus,7)<<3u);
    put(bus,0xb6,index);
    uint8_t low=bus->read(bus->context,(uint16_t)((us ? 0x4848u : 0x4842u)+index));
    put(bus,0xb3,0);
    for (unsigned i=0;i<4u;++i) {
        uint8_t carry=(uint8_t)(low>>7u);
        low=(uint8_t)(low<<1u);
        put(bus,0xb3,(uint8_t)((zp(bus,0xb3)<<1u)|carry));
    }
    put(bus,0xb2,low);
    return true;
}

bool theron_v1_bitmap_setup_destination(const TheronV1BitmapBlockBus *bus,
    bool us, bool decimal_mode)
{
    if (!valid(bus,decimal_mode)) return false;
    uint8_t index=zp(bus,0xb6);
    uint16_t table=(uint16_t)((us ? 0x484au : 0x4844u)+index);
    put(bus,0xaa,bus->read(bus->context,table));
    put(bus,0xab,bus->read(bus->context,(uint16_t)(table+1u)));
    unsigned rows=zp(bus,0xba)>>3u;
    for (unsigned i=0;i<rows;++i) add_row(bus);
    copy_pair(bus,0xaa,0xb4);
    unsigned columns=zp(bus,0xbb)>>3u;
    if (columns) {
        for (unsigned i=0;i<columns;++i) add_column(bus);
        copy_pair(bus,0xb4,0xaa);
    }
    put(bus,0xba,(uint8_t)(zp(bus,0xba)&7u));
    put(bus,0xbb,(uint8_t)(zp(bus,0xbb)&7u));
    return true;
}

bool theron_v1_bitmap_setup(const TheronV1BitmapBlockBus *bus,
    bool us, bool decimal_mode)
{
    return theron_v1_bitmap_setup_parameters(bus,us,decimal_mode) &&
           theron_v1_bitmap_setup_destination(bus,us,decimal_mode);
}
