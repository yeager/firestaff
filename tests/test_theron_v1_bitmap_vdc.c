#include "theron_v1_bitmap_vdc.h"
#include "theron_test_bitmap_media.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static Theron_V1_VdcDevice device;
static uint8_t source[32];

int main(int argc, char **argv)
{
    TheronV1BitmapBankSource banks;
    load_bitmap_banks(argc,argv,&banks);
    memcpy(source,banks.tables[0],sizeof source);
    theron_v1_vdc_device_init(&device);
    assert(theron_v1_bitmap_direct_to_vdc(&device, 0x7ff8, source));
    assert(!memcmp(device.vram + 0xfff0, source, 16));
    for (unsigned i = 0; i < 16; ++i) assert(device.vram[i] == 0);
    assert(device.ports.selected == 2 && device.ports.registers[0] == 0x8008);
    theron_v1_vdc_device_write(&device, 0, 0, NULL);
    theron_v1_vdc_device_write(&device, 2, 8, NULL);
    theron_v1_vdc_device_write(&device, 3, 0, NULL);
    theron_v1_vdc_device_write(&device, 0, 2, NULL);
    assert(theron_v1_bitmap_banked_to_vdc(&device, &banks, 0x69, source));
    for (unsigned i = 0; i < 16; ++i) {
        unsigned base = (i / 8) * 16 + i % 8;
        assert(device.vram[16 + i * 2] == source[base]);
        assert(device.vram[17 + i * 2] == source[base + 8]);
    }
    assert(theron_v1_bitmap_banked_to_vdc(&device, &banks, 0x71, source));
    assert(device.vram[48] == banks.tables[1][source[0]] &&
           device.vram[49] == banks.tables[1][source[8]]);
    {
        uint16_t address = device.ports.registers[0];
        assert(!theron_v1_bitmap_banked_to_vdc(&device, &banks, 0x70, source));
        assert(device.ports.registers[0] == address);
        device.ports.selected = 0;
        assert(!theron_v1_bitmap_banked_to_vdc(&device, &banks, 0x69, source));
        assert(!theron_v1_bitmap_direct_to_vdc(&device, 0, NULL));
    }
    puts("PASS: source bitmap uploads through native VDC ports");
    return 0;
}
