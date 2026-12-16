#include "theron_v1_rect_vdc.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static Theron_V1_VdcDevice device;
static uint16_t reference[32768];

int main(void)
{
    TheronV1RectSurface surface = {0x4800, 0x90};
    uint8_t descriptor[5] = {1, 0, 0, 64, 29};
    for (unsigned trial = 0; trial < 80; ++trial) {
        theron_v1_vdc_device_init(&device);
        for (unsigned i = 0; i < 32768; ++i) {
            reference[i] = (uint16_t)(i * 193u + trial * 7919u);
            device.vram[2 * i] = (uint8_t)reference[i];
            device.vram[2 * i + 1] = (uint8_t)(reference[i] >> 8u);
        }
        descriptor[0] = (uint8_t)(trial & 15u);
        descriptor[1] = (uint8_t)(trial % 8u);
        descriptor[2] = (uint8_t)((trial * 3u) % 8u);
        assert(theron_v1_rect_draw(reference, 32768, &surface, descriptor));
        assert(theron_v1_rect_draw_to_vdc(&device, &surface, descriptor));
        for (unsigned i = 0; i < 32768; ++i)
            assert(reference[i] == (uint16_t)(device.vram[2 * i] |
                                          ((uint16_t)device.vram[2 * i + 1] << 8u)));
        assert(device.ports.selected == 2);
    }
    device.ports.registers[5] = 0x0800;
    assert(!theron_v1_rect_draw_to_vdc(&device, &surface, descriptor));
    device.ports.registers[5] = 0;
    surface.base_word = 0x7fff;
    assert(!theron_v1_rect_draw_to_vdc(&device, &surface, descriptor));
    puts("PASS: rectangle source projection through native VDC ports");
    return 0;
}
