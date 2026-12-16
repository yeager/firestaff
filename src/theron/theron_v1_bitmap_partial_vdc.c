#include "theron_v1_bitmap_partial_vdc.h"

#include <stddef.h>

static uint8_t zp(const TheronV1BitmapBlockBus *bus, unsigned address)
{
    return bus->read(bus->context,(uint16_t)(0x2000u | (address & 255u)));
}

static void port(Theron_V1_VdcDevice *device, uint8_t p, uint8_t v)
{
    (void)theron_v1_vdc_device_write(device,p,v,NULL);
}

static void address_register(Theron_V1_VdcDevice *device, uint8_t reg,
                             uint16_t address)
{
    port(device,0,reg);
    port(device,2,(uint8_t)address);
    port(device,3,(uint8_t)(address >> 8));
}

static bool transfer(Theron_V1_VdcDevice *device, const TheronV1BitmapBlockBus *bus,
                     unsigned x, unsigned low_zp, unsigned high_zp, bool masked)
{
    for (; x < 8u; ++x) {
        for (unsigned high = 0; high < 2; ++high) {
            uint8_t old = 0, index, value;
            if (masked) {
                if (!theron_v1_vdc_device_read_vrr(device,(uint8_t)(2u + high),&old))
                    return false;
                old &= zp(bus,0x82u + x);
            }
            index = zp(bus,(high ? high_zp : low_zp) + x);
            value = bus->read(bus->context,(uint16_t)(0xa000u + index));
            port(device,(uint8_t)(2u + high),(uint8_t)(old | value));
        }
    }
    return true;
}

bool theron_v1_bitmap_partial_to_vdc(Theron_V1_VdcDevice *device,
                                      const TheronV1BitmapBlockBus *bus)
{
    uint16_t base, offset, destination, second;
    uint8_t rows, control;
    bool masked;
    if (!device || !bus || !bus->read || !bus->write) return false;
    rows = zp(bus,0x92);
    control = zp(bus,0x9b);
    masked = (control & 1u) != 0;
    base = (uint16_t)zp(bus,0x21);
    base |= (uint16_t)zp(bus,0x22) << 8;
    offset = (uint16_t)zp(bus,0x94);
    offset |= (uint16_t)zp(bus,0x95) << 8;
    destination = (uint16_t)(base + offset);
    if (!rows || rows > 8u || (masked && destination >= 0x8000u)) return false;
    /* $CA98 sets MARR and MAWR to the same initial address. */
    port(device,0,1);
    port(device,2,(uint8_t)destination);
    port(device,3,(uint8_t)(destination >> 8));
    port(device,0,0);
    port(device,2,(uint8_t)destination);
    port(device,3,(uint8_t)(destination >> 8));
    port(device,0,2);
    bus->write(bus->context,0x209a,(uint8_t)(destination >> 8));
    bus->write(bus->context,0x2099,(uint8_t)(destination + 8u));
    if (!transfer(device,bus,8u - rows,0x62,0x6a,masked)) return false;
    second = (uint16_t)((destination & 0xff00u) | (uint8_t)(destination + 8u));
    /* The masked branch reloads MARR for the second pass. The plain
     * branch changes only MAWR. Both restore the starting X. */
    if (masked) address_register(device,1,second);
    address_register(device,0,second);
    port(device,0,2);
    return transfer(device,bus,8u - rows,0x72,0x7a,masked);
}
