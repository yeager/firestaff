#include "theron_v1_bitmap_readback.h"

#include <assert.h>
#include <stddef.h>
#include <string.h>

typedef struct {
    Theron_V1_VdcDevice *device;
    uint8_t bytes[32];
    unsigned count;
    uint16_t start, increment;
} Capture;

static void write_byte(void *context, uint16_t address, uint8_t value)
{
    Capture *c = context;
    assert(c->count < 32 && address == 0x2062u + c->count);
    assert(c->device->ports.selected == 2);
    assert(c->device->ports.registers[1] ==
        (uint16_t)(c->start + ((c->count + 1u) / 2u) * c->increment));
    c->bytes[c->count++] = value;
}

static uint16_t word_at(unsigned address)
{
    return (uint16_t)(address * 137u + 0x1234u);
}

int main(void)
{
    static Theron_V1_VdcDevice device, before;
    static const unsigned increments[] = {1, 32, 64, 128};
    const uint16_t starts[] = {0, 0x1234, 0x7fff};
    for (unsigned inc = 0; inc < 4; ++inc)
        for (unsigned j = 0; j < sizeof starts / sizeof starts[0]; ++j) {
            theron_v1_vdc_device_init(&device);
            device.ports.registers[5] = (uint16_t)(inc << 11);
            for (unsigned a = 0; a < 32768; ++a) {
                uint16_t w = word_at(a);
                device.vram[2*a] = (uint8_t)w;
                device.vram[2*a+1] = (uint8_t)(w >> 8);
            }
            Capture c = {.device=&device, .start=starts[j], .increment=increments[inc]};
            TheronV1BitmapBlockBus bus = {.context=&c, .write=write_byte};
            assert(theron_v1_bitmap_readback(&device, &bus, starts[j]));
            assert(c.count == 32 && device.ports.selected == 2);
            for (unsigned b = 0; b < 32; ++b) {
                uint16_t w = word_at((starts[j] + (b / 2u) * increments[inc]) & 0x7fff);
                assert(c.bytes[b] == (uint8_t)(w >> ((b & 1u) * 8u)));
            }
        }
    memcpy(&before, &device, sizeof before);
    Capture c = {.device=&device};
    TheronV1BitmapBlockBus bus = {.context=&c, .write=write_byte};
    assert(!theron_v1_bitmap_readback(&device, &bus, 0x8000));
    assert(!theron_v1_bitmap_readback(&device, NULL, 0));
    assert(!theron_v1_bitmap_readback(NULL, &bus, 0));
    bus.write = NULL;
    assert(!theron_v1_bitmap_readback(&device, &bus, 0));
    assert(!c.count && !memcmp(&before, &device, sizeof before));
    return 0;
}
