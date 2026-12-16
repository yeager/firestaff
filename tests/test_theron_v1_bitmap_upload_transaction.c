#include "theron_v1_bitmap_upload_transaction.h"

#include <assert.h>
#include <string.h>

/* Controlled bus inputs exercise the transaction boundaries. Original-media
 * and cold-trace checks for each source routine run in their own tests. */
typedef struct {
    uint8_t bytes[65536];
    uint16_t writes[96];
    uint8_t values[96];
    size_t count;
} BusFixture;

static BusFixture memory, before;
static Theron_V1_VdcDevice device, original;
static uint8_t expected_vram[65536];

static uint8_t read_byte(void *context, uint16_t address)
{
    return ((BusFixture *)context)->bytes[address];
}

static void write_byte(void *context, uint16_t address, uint8_t value)
{
    BusFixture *bus = context;
    assert(bus->count < sizeof bus->writes / sizeof bus->writes[0]);
    bus->writes[bus->count] = address;
    bus->values[bus->count++] = value;
    bus->bytes[address] = value;
}

static void reset(void)
{
    memset(&memory, 0, sizeof memory);
    theron_v1_vdc_device_init(&device);
    for (unsigned i = 0; i < sizeof device.vram; ++i)
        device.vram[i] = (uint8_t)(i * 13u + (i >> 7));
    for (unsigned i = 0; i < 32; ++i)
        memory.bytes[0x2062u + i] = (uint8_t)(0x80u + i);
    memory.bytes[0x20b4] = 0x20;
    memory.bytes[0x20b5] = 0x01;
    memory.bytes[0x20b7] = 5;
    memory.bytes[0x20ad] = 8;
    memory.bytes[0x20b8] = 8;
    memory.bytes[0x20a7] = 2;
}

static void check_upload(const uint8_t buffer[32])
{
    memcpy(expected_vram, original.vram, sizeof expected_vram);
    memcpy(expected_vram + 2u * 0x120u, buffer, 32);
    assert(!memcmp(device.vram, expected_vram, sizeof expected_vram));
    assert(device.ports.selected == 2);
    assert(device.ports.registers[0] == 0x130);
    assert(!memcmp(memory.bytes + 0x2062, buffer, 32));
}

static void direct(void)
{
    uint8_t buffer[32];
    TheronV1BitmapBlockBus bus = {&memory, read_byte, write_byte, NULL};
    reset();
    original = device;
    memcpy(buffer, memory.bytes + 0x2062, 32);
    assert(theron_v1_bitmap_upload_transaction(&device, &bus, false));
    assert(memory.count == 1 && memory.writes[0] == 0x20a7 && memory.values[0] == 3);
    check_upload(buffer);
}

static void readback(bool latch)
{
    uint8_t buffer[32];
    TheronV1BitmapBlockBus bus = {&memory, read_byte, write_byte, NULL};
    reset();
    if (latch) {
        memory.bytes[0x20a7] = 0;
    } else {
        memory.bytes[0x20b1] = 2;
        memory.bytes[0x20ba] = 1;
        memory.bytes[0x20ad] = 4;
        memory.bytes[0x20b8] = 3;
    }
    original = device;
    memcpy(buffer, original.vram + 2u * 0x120u, 32);
    unsigned first = latch ? 0u : 1u, end = latch ? 8u : 4u;
    uint8_t a9 = latch ? 0xffu : 0x3cu;
    uint8_t a8 = (uint8_t)~a9;
    for (unsigned row = first; row < end; ++row)
        for (unsigned plane = 0; plane < 4; ++plane) {
            unsigned index = (plane >= 2 ? 16u : 0u) + 2u * row + (plane & 1u);
            buffer[index] = (uint8_t)((buffer[index] & a8) |
                ((5u & (1u << plane)) ? a9 : 0u));
        }
    assert(theron_v1_bitmap_upload_transaction(&device, &bus, false));
    size_t w = 0;
    if (latch) {
        assert(memory.writes[w] == 0x20a7 && memory.values[w] == 1);
        ++w;
    }
    for (unsigned i = 0; i < 32; ++i, ++w) {
        assert(memory.writes[w] == 0x2062u + i);
        assert(memory.values[w] == original.vram[2u * 0x120u + i]);
    }
    assert(memory.writes[w++] == 0x20a9);
    assert(memory.writes[w++] == 0x20a8);
    assert(memory.writes[w++] == 0x20a9);
    assert(memory.writes[w++] == 0x20a8);
    for (unsigned row = first; row < end; ++row)
        for (unsigned plane = 0; plane < 4; ++plane, ++w) {
            unsigned index = (plane >= 2 ? 16u : 0u) + 2u * row + (plane & 1u);
            assert(memory.writes[w] == 0x2062u + index && memory.values[w] == buffer[index]);
        }
    assert(w == memory.count && memory.bytes[0x20a9] == a9 && memory.bytes[0x20a8] == a8);
    check_upload(buffer);
}

static void invalid(void)
{
    TheronV1BitmapBlockBus bus = {&memory, read_byte, write_byte, NULL};
    reset();
    original = device;
    before = memory;
    assert(!theron_v1_bitmap_upload_transaction(&device, &bus, true));
    assert(!memcmp(&device, &original, sizeof device) && !memcmp(&memory, &before, sizeof memory));
    memory.bytes[0x20b1] = 8;
    before = memory;
    assert(!theron_v1_bitmap_upload_transaction(&device, &bus, false));
    assert(!memcmp(&device, &original, sizeof device) && !memcmp(&memory, &before, sizeof memory));
    memory.bytes[0x20b1] = 0;
    memory.bytes[0x20a7] = 0;
    memory.bytes[0x20b5] = 0x80;
    before = memory;
    assert(!theron_v1_bitmap_upload_transaction(&device, &bus, false));
    assert(!memcmp(&device, &original, sizeof device) && !memcmp(&memory, &before, sizeof memory));
}

int main(void)
{
    direct();
    readback(true);
    readback(false);
    invalid();
    return 0;
}
