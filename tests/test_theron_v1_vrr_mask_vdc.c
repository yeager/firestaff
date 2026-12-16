#include "theron_v1_vrr_mask_vdc.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static Theron_V1_VdcDevice device, before;

/* Protocol used by verify_theron_pce_fast_vram_rmw.py. */
static int tiles(void)
{
    unsigned value, mask, control;
    int status;
    while ((status = scanf("%u", &value)) != EOF) {
        if (status != 1 || value > 255u) return 1;
        theron_v1_vdc_device_init(&device);
        device.vram[0] = (uint8_t)value;
        for (unsigned i = 1; i < 32; ++i) {
            if (scanf("%u", &value) != 1 || value > 255u) return 1;
            device.vram[i] = (uint8_t)value;
        }
        if (scanf("%u %u", &mask, &control) != 2 || mask > 255u ||
            control > 255u ||
            !theron_v1_vrr_mask_to_vdc(&device, 0, 0, 8,
                                       (uint8_t)mask, (uint8_t)control))
            return 1;
        for (unsigned i = 0; i < 32; ++i)
            if (printf("%u%c", device.vram[i], i == 31 ? '\n' : ' ') < 0)
                return 1;
    }
    return ferror(stdin) || ferror(stdout);
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--tiles") == 0) return tiles();
    if (argc != 1) return 1;
    for (unsigned trial = 0; trial < 160; ++trial) {
        unsigned address = trial == 0 ? 0u : trial == 1 ? 0x7ff0u :
            (trial * 197u) % 0x7ff1u;
        unsigned first = trial % 8u, height = 1u + (trial / 3u) % 8u;
        uint8_t mask = (uint8_t)(trial * 71u + 13u);
        uint8_t control = (uint8_t)(trial * 29u);
        theron_v1_vdc_device_init(&device);
        for (unsigned i = 0; i < sizeof(device.vram); ++i)
            device.vram[i] = (uint8_t)(i * 43u + trial * 17u + (i >> 7u));
        before = device;
        assert(theron_v1_vrr_mask_to_vdc(&device, (uint16_t)address,
            (uint8_t)first, (uint8_t)height, mask, control));
        for (unsigned i = 0; i < sizeof(device.vram); ++i) {
            uint8_t expected = before.vram[i];
            if (i >= 2u * address && i < 2u * address + 32u) {
                unsigned byte = i - 2u * address;
                unsigned row = (byte % 16u) / 2u;
                unsigned plane = (byte / 16u) * 2u + byte % 2u;
                if (row >= first && row < first + height)
                    expected = (uint8_t)((expected & (uint8_t)~mask) |
                        ((control & (1u << plane)) ? mask : 0u));
            }
            assert(device.vram[i] == expected);
        }
        assert(device.ports.selected == 2u);
        assert(device.ports.registers[0] == address + 16u);
        assert(device.ports.registers[1] == address + 16u);
    }
    before = device;
    assert(!theron_v1_vrr_mask_to_vdc(&device, 0x7ff1u, 0, 1, 0, 0));
    assert(!theron_v1_vrr_mask_to_vdc(&device, 0, 8, 1, 0, 0));
    assert(!theron_v1_vrr_mask_to_vdc(&device, 0, 0, 0, 0, 0));
    assert(memcmp(&device, &before, sizeof(device)) == 0);
    device.ports.registers[5] = 0x0800u;
    before = device;
    assert(!theron_v1_vrr_mask_to_vdc(&device, 0, 0, 1, 0, 0));
    assert(memcmp(&device, &before, sizeof(device)) == 0);
    puts("PASS: native VRR masked-plane VDC transfer");
    return 0;
}
