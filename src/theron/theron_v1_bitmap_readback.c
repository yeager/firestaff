#include "theron_v1_bitmap_readback.h"

bool theron_v1_bitmap_readback(Theron_V1_VdcDevice *device,
    const TheronV1BitmapBlockBus *bus, uint16_t destination)
{
    if (!device || !bus || !bus->write || destination >= 0x8000u) return false;
    /* ST0 #1, TII $20B4,$0002,2, ST0 #2. */
    theron_v1_vdc_device_write(device, 0, 1, NULL);
    theron_v1_vdc_device_write(device, 2, (uint8_t)destination, NULL);
    theron_v1_vdc_device_write(device, 3, (uint8_t)(destination >> 8u), NULL);
    theron_v1_vdc_device_write(device, 0, 2, NULL);
    /* TAI $0002,$2062,32 alternates the source ports. */
    for (unsigned i = 0; i < 32; ++i) {
        uint8_t value;
        if (!theron_v1_vdc_device_read_vrr(device, (uint8_t)(2u + (i & 1u)), &value))
            return false; /* Unreachable for a loaded, supported MARR. */
        bus->write(bus->context, (uint16_t)(0x2062u + i), value);
    }
    return true;
}
