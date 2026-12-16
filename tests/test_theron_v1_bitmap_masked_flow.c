#include "theron_v1_bitmap_masked_flow.h"

#include <assert.h>
#include <string.h>

static uint8_t memory[65536], expected_vram[65536];
static Theron_V1_VdcDevice device, original;
static unsigned commit_count;
static uint16_t commit_addresses[16], commit_words[16];

static uint8_t read_byte(void *context, uint16_t address)
{
    (void)context;
    return memory[address];
}

static void write_byte(void *context, uint16_t address, uint8_t value)
{
    (void)context;
    memory[address] = value;
}

static void commit(void *context, uint16_t address, uint16_t word)
{
    (void)context;
    assert(commit_count < 16);
    commit_addresses[commit_count] = address;
    commit_words[commit_count++] = word;
}

static uint16_t word_at(uint16_t address)
{
    unsigned a = 2u*(address & 0x7fffu);
    return (uint16_t)(expected_vram[a] | ((unsigned)expected_vram[a+1] << 8u));
}

/* Independent buffered VRR and VWR reference, including prefetch ordering. */
static void reference_half(unsigned half, unsigned first, unsigned end,
                           uint16_t *marr, uint16_t *mawr, uint16_t *buffer,
                           unsigned increment)
{
    for (unsigned i = first; i < end; ++i) {
        uint8_t mask = memory[0x2082u+i];
        uint8_t lo = (uint8_t)(((uint8_t)*buffer & mask) |
            memory[0xa000u + memory[0x2062u+16u*half+i]]);
        uint8_t hi = (uint8_t)(((*buffer >> 8u) & mask) |
            memory[0xa000u + memory[0x206au+16u*half+i]]);
        *marr = (uint16_t)(*marr + increment);
        *buffer = word_at(*marr);
        unsigned a = 2u * *mawr;
        assert(*mawr < 0x8000 && commit_count < 16);
        expected_vram[a] = lo; expected_vram[a+1] = hi;
        commit_addresses[commit_count] = *mawr;
        commit_words[commit_count++] = (uint16_t)(lo | ((unsigned)hi << 8u));
        *mawr = (uint16_t)(*mawr + increment);
    }
}

int main(void)
{
    static const unsigned increments[] = {1, 32, 64, 128};
    TheronV1BitmapBlockBus bus = {NULL, read_byte, write_byte, NULL};
    for (unsigned rows = 0; rows < 8; ++rows)
        for (unsigned mode = 0; mode < 2; ++mode)
            for (unsigned inc = 0; inc < 4; ++inc) {
                memset(memory, 0, sizeof memory);
                theron_v1_vdc_device_init(&device);
                device.ports.registers[5] = (uint16_t)(inc << 11u);
                for (unsigned i = 0; i < sizeof device.vram; ++i)
                    device.vram[i] = (uint8_t)(i*13u + (i >> 7u));
                memcpy(expected_vram, device.vram, sizeof expected_vram);
                for (unsigned i = 0; i < 32; ++i) memory[0x2062u+i] = (uint8_t)(i*11u+5u);
                for (unsigned i = 0; i < 8; ++i) memory[0x2082u+i] = (uint8_t)(i*29u+3u);
                for (unsigned i = 0; i < 256; ++i) memory[0xa000u+i] = (uint8_t)(i*31u+9u);
                memory[0x2092] = (uint8_t)rows; memory[0x209b] = 1;
                memory[0x2021] = 0xfc; memory[0x2022] = 0x12;
                memory[0x2094] = 3; memory[0x2096] = 0xf0;
                memory[0x2027] = (uint8_t)mode;
                uint8_t masks[8]; memcpy(masks, memory+0x2082, 8);
                if (mode)
                    for (unsigned i = 0; i < 8; ++i) masks[i] = memory[0xa000u+masks[i]];
                uint16_t initial = (uint16_t)(0x1200u | ((0xfcu+rows)&255u));
                uint16_t marr = initial, mawr = initial, buffer = word_at(marr);
                commit_count = 0;
                if (mode) memcpy(memory+0x2082,masks,8);
                reference_half(0,0,8u-rows,&marr,&mawr,&buffer,increments[inc]);
                if (rows) {
                    marr = mawr = (uint16_t)((initial & 0xff00u) | (uint8_t)(initial+8u));
                    buffer = word_at(marr);
                }
                reference_half(1,0,8u-rows,&marr,&mawr,&buffer,increments[inc]);
                if (rows) {
                    marr = mawr = 0x12ff; buffer = word_at(marr);
                    reference_half(0,8u-rows,8,&marr,&mawr,&buffer,increments[inc]);
                    marr = mawr = 0x1207; buffer = word_at(marr);
                    reference_half(1,8u-rows,8,&marr,&mawr,&buffer,increments[inc]);
                }
                assert(commit_count == 16);
                uint16_t expected_addresses[16], expected_words[16];
                memcpy(expected_addresses,commit_addresses,sizeof expected_addresses);
                memcpy(expected_words,commit_words,sizeof expected_words);
                /* Restore the source masks before invoking the implementation. */
                for (unsigned i = 0; i < 8; ++i) memory[0x2082u+i] = (uint8_t)(i*29u+3u);
                commit_count = 0;
                theron_v1_vdc_device_set_vwr_observer(&device,commit,NULL);
                assert(theron_v1_bitmap_masked_flow(&device,&bus,false));
                assert(commit_count == 16 && !memcmp(device.vram,expected_vram,sizeof expected_vram));
                assert(!memcmp(commit_addresses,expected_addresses,sizeof expected_addresses));
                assert(!memcmp(commit_words,expected_words,sizeof expected_words));
                assert(!memcmp(memory+0x2082,masks,8));
                assert(memory[0x2021] == 0xec && memory[0x2022] == 0x12);
            }
    memset(memory,0,sizeof memory); theron_v1_vdc_device_init(&device);
    original = device; commit_count = 0;
    assert(!theron_v1_bitmap_masked_flow(&device,&bus,true));
    assert(!theron_v1_bitmap_masked_flow(&device,&bus,false));
    memory[0x209b] = 1; memory[0x2092] = 8;
    assert(!theron_v1_bitmap_masked_flow(&device,&bus,false));
    memory[0x2092] = 0; memory[0x2022] = 0x80;
    assert(!theron_v1_bitmap_masked_flow(&device,&bus,false));
    assert(!memcmp(&device,&original,sizeof device) && !commit_count);
    return 0;
}
