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
    uint8_t mpr5, const uint8_t source[32])
{
    uint16_t words[16];
    if (!device || device->ports.selected != 2u ||
        !theron_v1_bitmap_upload_banked(mpr5, source, words)) return false;
    upload_words(device, words);
    return true;
}
