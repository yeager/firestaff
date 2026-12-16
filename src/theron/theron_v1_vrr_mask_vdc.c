#include "theron_v1_vrr_mask_vdc.h"

#include <stddef.h>

bool theron_v1_vrr_mask_to_vdc(Theron_V1_VdcDevice *device, uint16_t address,
    uint8_t first_row, uint8_t height, uint8_t mask, uint8_t control)
{
    uint8_t input[32], output[32];
    if (!device || address > THERON_V1_VDC_VRAM_WORDS - 16u ||
        (device->ports.registers[5] & 0x1800u) ||
        first_row >= 8u || !height || height > 8u)
        return false;

    /* $B9B9 selects MARR, $B9BB loads $20B4, $B9C3 selects VWR.
     * TAI at $B9C5 reads alternating low and high VRR bytes. */
    theron_v1_vdc_device_write(device, 0, 1, NULL);
    theron_v1_vdc_device_write(device, 2, (uint8_t)address, NULL);
    theron_v1_vdc_device_write(device, 3, (uint8_t)(address >> 8u), NULL);
    theron_v1_vdc_device_write(device, 0, 2, NULL);
    for (unsigned i = 0; i < 32; ++i) {
        if (!theron_v1_vdc_device_read_vrr(device, (uint8_t)(2u + (i & 1u)), &input[i]))
            return false;
    }
    if (!theron_v1_vrr_mask_buffer(input, first_row, height, mask, control, output))
        return false;

    /* $B9F1 selects MAWR and reloads the same address. $B9FC
     * transfers the complete scratch buffer to alternating VWR ports. */
    theron_v1_vdc_device_write(device, 0, 0, NULL);
    theron_v1_vdc_device_write(device, 2, (uint8_t)address, NULL);
    theron_v1_vdc_device_write(device, 3, (uint8_t)(address >> 8u), NULL);
    theron_v1_vdc_device_write(device, 0, 2, NULL);
    for (unsigned i = 0; i < 32; ++i)
        theron_v1_vdc_device_write(device, (uint8_t)(2u + (i & 1u)), output[i], NULL);
    return true;
}
