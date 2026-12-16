#include "theron_v1_bitmap_lookup_flow.h"
#include "theron_v1_bitmap_advance.h"
#include "theron_v1_bitmap_partial_vdc.h"
#include "theron_v1_bitmap_vdc.h"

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

static void address_register(Theron_V1_VdcDevice *device, uint8_t reg,
                             uint16_t address)
{
    port(device, 0, reg);
    port(device, 2, (uint8_t)address);
    port(device, 3, (uint8_t)(address >> 8u));
}

/* The patched jump selects the first 8-$92 entries in each half.
 * The unrolled path reloads MAWR from $99/$9A between halves. */
static void lookup_words(Theron_V1_VdcDevice *device,
                         const TheronV1BitmapBlockBus *bus,
                         unsigned half, unsigned count)
{
    for (unsigned i = 0; i < count; ++i) {
        uint8_t index = zp(bus, 0x62u + 16u * half + i);
        port(device, 2, bus->read(bus->context, (uint16_t)(0xa000u + index)));
        index = zp(bus, 0x6au + 16u * half + i);
        port(device, 3, bus->read(bus->context, (uint16_t)(0xa000u + index)));
    }
}

bool theron_v1_bitmap_lookup_plain(Theron_V1_VdcDevice *device,
    const TheronV1BitmapBlockBus *bus, bool decimal_mode)
{
    if (!device || !bus || !bus->read || !bus->write || decimal_mode ||
        zp(bus, 0x92) || (zp(bus, 0x9b) & 1u)) return false;
    uint8_t lo = zp(bus, 0x21), hi = zp(bus, 0x22);
    uint16_t destination = (uint16_t)(lo | ((unsigned)hi << 8u));
    address_register(device, 1, destination);
    address_register(device, 0, destination);
    port(device, 0, 2);
    store(bus, 0x99, (uint8_t)(lo + 8u));
    store(bus, 0x9a, hi);
    return theron_v1_bitmap_lookup_half_to_vdc(device, bus, 0) &&
           theron_v1_bitmap_lookup_half_to_vdc(device, bus, 1);
}

bool theron_v1_bitmap_lookup_flow(Theron_V1_VdcDevice *device,
    const TheronV1BitmapBlockBus *bus, bool decimal_mode)
{
    if (!device || !bus || !bus->read || !bus->write || decimal_mode) return false;
    uint8_t rows = zp(bus, 0x92), control = zp(bus, 0x9b);
    if (rows > 7u || (control & 1u)) return false;

    if (!rows) {
        if (!theron_v1_bitmap_lookup_plain(device, bus, decimal_mode)) return false;
    } else {
        /* $C6EC discards the carry from the low-byte addition. */
        uint8_t lo = (uint8_t)(zp(bus, 0x21) + rows), hi = zp(bus, 0x22);
        uint16_t destination = (uint16_t)(lo | ((unsigned)hi << 8u));
        address_register(device, 1, destination);
        address_register(device, 0, destination);
        port(device, 0, 2);
        store(bus, 0x99, (uint8_t)(lo + 8u));
        store(bus, 0x9a, hi);
        lookup_words(device, bus, 0, 8u - rows);
        address_register(device, 0, (uint16_t)((hi << 8u) | (uint8_t)(lo + 8u)));
        port(device, 0, 2);
        lookup_words(device, bus, 1, 8u - rows);
    }

    /* $C71A invokes $CA98 only when $92 is nonzero. */
    if (rows && !theron_v1_bitmap_partial_to_vdc(device, bus)) return false;

    TheronV1BitmapAdvance state;
    TheronV1BitmapAdvanceAction action;
    state.source_base = (uint16_t)(zp(bus, 0xa0) | ((unsigned)zp(bus, 0xa1) << 8u));
    state.destination = (uint16_t)(zp(bus, 0x21) | ((unsigned)zp(bus, 0x22) << 8u));
    state.cursor = zp(bus, 0x20);
    state.step = zp(bus, 0x96);
    state.call_flag = 0;
    uint16_t old_base = state.source_base, old_dest = state.destination;
    uint8_t old_cursor = state.cursor;
    if (!theron_v1_bitmap_advance_begin(&state, false, &action) ||
        action != THERON_BITMAP_ADVANCE_DONE) return false;
    if (old_cursor >= 0xc8u) {
        store(bus, 0x20, state.cursor);
        store(bus, 0xa0, (uint8_t)state.source_base);
        if ((old_base >> 8u) != (state.source_base >> 8u))
            store(bus, 0xa1, (uint8_t)(state.source_base >> 8u));
    }
    if ((old_dest >> 8u) != (state.destination >> 8u))
        store(bus, 0x22, (uint8_t)(state.destination >> 8u));
    store(bus, 0x21, (uint8_t)state.destination);
    return true;
}
