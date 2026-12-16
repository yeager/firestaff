#include "theron_v1_outline_vdc.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static Theron_V1_VdcDevice device, before;
static uint16_t reference[0x8000];

static void print_address(void *context, uint16_t address, uint16_t word)
{
    (void)context;
    (void)word;
    printf("%u\n", (unsigned)address);
}

int main(int argc, char **argv)
{
    const TheronV1RectSurface surface = {0x4800, 0x90};
    const uint8_t sample[4] = {2, 20, 9, 26};
    if (argc == 2 && !strcmp(argv[1], "--addresses")) {
        theron_v1_vdc_device_init(&device);
        theron_v1_vdc_device_set_vwr_observer(&device, print_address, NULL);
        return !theron_v1_outline_to_vdc(&device, &surface, 2, sample) ||
               fflush(stdout) == EOF;
    }
    if (argc == 2 && (!strcmp(argv[1], "--sample") || !strcmp(argv[1], "--mask"))) {
        uint8_t color = !strcmp(argv[1], "--mask") ? 15 : 2;
        theron_v1_vdc_device_init(&device);
        assert(theron_v1_outline_to_vdc(&device, &surface, color, sample));
        return fwrite(device.vram, 1, sizeof(device.vram), stdout) != sizeof(device.vram);
    }
    if (argc != 1) return 1;
    for (unsigned trial = 0; trial < 96; ++trial) {
        uint8_t record[4];
        record[0] = (uint8_t)(trial % 60u);
        record[1] = (uint8_t)(record[0] + (trial * 13u) % (72u - record[0]));
        record[2] = (uint8_t)(trial % 50u);
        record[3] = (uint8_t)(record[2] + 1u + (trial * 7u) % (63u - record[2]));
        theron_v1_vdc_device_init(&device);
        for (unsigned i = 0; i < 0x8000; ++i) {
            reference[i] = (uint16_t)(i * 193u + trial * 7919u);
            device.vram[2u * i] = (uint8_t)reference[i];
            device.vram[2u * i + 1u] = (uint8_t)(reference[i] >> 8u);
        }
        assert(theron_v1_outline_draw(reference, 0x8000, &surface, (uint8_t)trial, record));
        assert(theron_v1_outline_to_vdc(&device, &surface, (uint8_t)trial, record));
        for (unsigned i = 0; i < 0x8000; ++i)
            assert(reference[i] == (uint16_t)(device.vram[2u * i] |
                ((uint16_t)device.vram[2u * i + 1u] << 8u)));
    }
    before = device;
    {
        const uint8_t invalid[4] = {3, 2, 1, 4};
        assert(!theron_v1_outline_to_vdc(&device, &surface, 1, invalid));
        assert(memcmp(&before, &device, sizeof(device)) == 0);
    }
    device.ports.registers[5] = 0x0800;
    before = device;
    assert(!theron_v1_outline_to_vdc(&device, &surface, 1, sample));
    assert(memcmp(&before, &device, sizeof(device)) == 0);
    puts("PASS: native outline VDC transfer");
    return 0;
}
