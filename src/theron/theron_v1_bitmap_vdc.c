#include "theron_v1_bitmap_vdc.h"
#include "theron_v1_bitmap_bank_source.h"
#include "theron_v1_bitmap_upload_source.h"

#include <stddef.h>

static void upload_words(Theron_V1_VdcDevice *device, const uint16_t words[16])
{
    for (unsigned i = 0; i < 16; ++i) {
        theron_v1_vdc_device_write(device, 2, (uint8_t)words[i], NULL);
        theron_v1_vdc_device_write(device, 3, (uint8_t)(words[i] >> 8u), NULL);
    }
}

bool theron_v1_bitmap_direct_to_vdc(Theron_V1_VdcDevice *device,
    uint16_t destination, const uint8_t source[32])
{
    uint16_t words[16];
    if (!device || !theron_v1_bitmap_upload_direct(source, words)) return false;
    theron_v1_vdc_device_write(device, 0, 0, NULL);
    theron_v1_vdc_device_write(device, 2, (uint8_t)destination, NULL);
    theron_v1_vdc_device_write(device, 3, (uint8_t)(destination >> 8u), NULL);
    theron_v1_vdc_device_write(device, 0, 2, NULL);
    upload_words(device, words);
    return true;
}

bool theron_v1_bitmap_banked_to_vdc(Theron_V1_VdcDevice *device,
    const TheronV1BitmapBankSource *banks, uint8_t mpr5, const uint8_t source[32])
{
    uint16_t words[16];
    if (!device || device->ports.selected != 2u ||
        !theron_v1_bitmap_upload_banked(banks, mpr5, source, words)) return false;
    upload_words(device, words);
    return true;
}

bool theron_v1_bitmap_lookup_half_to_vdc(Theron_V1_VdcDevice *device,
    const TheronV1BitmapBlockBus *bus, unsigned half)
{
    if (!device || device->ports.selected != 2u || !bus || !bus->read || half > 1u)
        return false;
    uint16_t low = (uint16_t)(0x2062u + half * 0x10u);
    for (unsigned i = 0; i < 8u; ++i) {
        uint8_t index = bus->read(bus->context, (uint16_t)(low + i));
        uint8_t value = bus->read(bus->context, (uint16_t)(0xa000u + index));
        theron_v1_vdc_device_write(device, 2, value, NULL);
        index = bus->read(bus->context, (uint16_t)(low + 8u + i));
        value = bus->read(bus->context, (uint16_t)(0xa000u + index));
        theron_v1_vdc_device_write(device, 3, value, NULL);
    }
    return true;
}
