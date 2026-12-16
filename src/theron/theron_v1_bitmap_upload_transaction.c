#include "theron_v1_bitmap_upload_transaction.h"
#include "theron_v1_bitmap_buffer_mutation.h"
#include "theron_v1_bitmap_readback.h"
#include "theron_v1_bitmap_selection.h"

#include <stddef.h>

static uint8_t zp(const TheronV1BitmapBlockBus *bus, unsigned address)
{
    return bus->read(bus->context, (uint16_t)(0x2000u | address));
}

static void store(const TheronV1BitmapBlockBus *bus, unsigned address, uint8_t value)
{
    bus->write(bus->context, (uint16_t)(0x2000u | address), value);
}

static void port(Theron_V1_VdcDevice *device, uint8_t p, uint8_t value)
{
    (void)theron_v1_vdc_device_write(device, p, value, NULL);
}

bool theron_v1_bitmap_upload_transaction(Theron_V1_VdcDevice *device,
    const TheronV1BitmapBlockBus *bus, bool decimal_mode)
{
    TheronV1BitmapSelection selection;
    TheronV1BitmapReadbackMask mask;
    if (!device || !bus || !bus->read || !bus->write || decimal_mode) return false;
    uint8_t b1 = zp(bus, 0xb1), ba = zp(bus, 0xba);
    uint8_t ad = zp(bus, 0xad), b8 = zp(bus, 0xb8), a7 = zp(bus, 0xa7);
    if (!theron_v1_bitmap_select(b1, ba, ad, b8, a7, &selection)) return false;
    uint16_t destination = zp(bus, 0xb4);
    destination |= (uint16_t)zp(bus, 0xb5) << 8;
    if (selection.action == THERON_BITMAP_READBACK) {
        unsigned end = (uint8_t)(ba + b8);
        if (end > 8u) end = 8u;
        if (destination >= 0x8000u || ba >= 8u || end <= ba ||
            !theron_v1_bitmap_readback_mask(b1, ad, false, &mask)) return false;
    }
    if (selection.write_a7) store(bus, 0xa7, selection.a7);
    if (selection.action == THERON_BITMAP_READBACK) {
        if (!theron_v1_bitmap_readback(device, bus, destination)) return false;
        /* $B9CD first stores the left mask and its complement. */
        uint8_t left = (uint8_t)(0xffu >> b1);
        store(bus, 0xa9, left);
        store(bus, 0xa8, (uint8_t)~left);
        if ((uint8_t)(b1 + ad - 1u) < 8u) {
            store(bus, 0xa9, mask.a9);
            store(bus, 0xa8, mask.a8);
        }
        if (!theron_v1_bitmap_buffer_mutate(bus)) return false;
    }
    /* $B9F0 loads MAWR and TIA reads each byte of the live buffer. */
    port(device, 0, 0);
    port(device, 2, (uint8_t)destination);
    port(device, 3, (uint8_t)(destination >> 8));
    port(device, 0, 2);
    for (unsigned i = 0; i < 32u; ++i)
        port(device, (uint8_t)(2u + (i & 1u)),
             bus->read(bus->context, (uint16_t)(0x2062u + i)));
    return true;
}
