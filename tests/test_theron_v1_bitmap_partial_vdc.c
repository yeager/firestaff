#include "theron_v1_bitmap_partial_vdc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t bytes[65536];
    uint16_t addresses[16], words[16];
    unsigned count;
} Fixture;

static uint8_t read_byte(void *context, uint16_t address)
{
    return ((Fixture *)context)->bytes[address];
}

static void write_byte(void *context, uint16_t address, uint8_t value)
{
    ((Fixture *)context)->bytes[address] = value;
}

static void observe(void *context, uint16_t address, uint16_t word)
{
    Fixture *f = context;
    assert(f->count < 16);
    f->addresses[f->count] = address;
    f->words[f->count++] = word;
}

static uint16_t word_at(const uint8_t *vram, unsigned address)
{
    unsigned i = (address & 0x7fffu) * 2u;
    return (uint16_t)(vram[i] | ((uint16_t)vram[i + 1u] << 8));
}

static void run(unsigned rows, bool masked, unsigned increment_mode, uint16_t dest)
{
    static const unsigned increments[] = {1,32,64,128};
    Fixture *f = calloc(1,sizeof *f);
    Theron_V1_VdcDevice *vdc = malloc(sizeof *vdc);
    uint8_t *expected = malloc(65536);
    TheronV1BitmapBlockBus bus = {f,read_byte,write_byte,NULL};
    unsigned marr = dest, mawr = dest, start = 8u - rows, commits = 0;
    uint16_t addresses[16], words[16];
    uint16_t prefetch;
    assert(f && vdc && expected);
    theron_v1_vdc_device_init(vdc);
    theron_v1_vdc_device_set_vwr_observer(vdc,observe,f);
    vdc->ports.registers[5] = (uint16_t)(increment_mode << 11);
    for (unsigned i = 0; i < 65536; ++i) {
        vdc->vram[i] = expected[i] = (uint8_t)(i * 37u + (i >> 7));
        f->bytes[i] = (uint8_t)(i * 19u + (i >> 5) + 7u);
    }
    f->bytes[0x2021] = (uint8_t)(dest - 0x12u);
    f->bytes[0x2022] = (uint8_t)((uint16_t)(dest - 0x12u) >> 8);
    f->bytes[0x2094] = 0x12;
    f->bytes[0x2095] = 0;
    f->bytes[0x2092] = (uint8_t)rows;
    f->bytes[0x209b] = (uint8_t)(masked ? 1 : 0);
    prefetch = word_at(expected,marr);
    for (unsigned half = 0; half < 2; ++half) {
        if (half) {
            mawr = (dest & 0xff00u) | (uint8_t)(dest + 8u);
            if (masked) { marr = mawr; prefetch = word_at(expected,marr); }
        }
        for (unsigned x = start; x < 8; ++x) {
            uint8_t result[2];
            for (unsigned hi = 0; hi < 2; ++hi) {
                unsigned index = f->bytes[0x2000u + (half ? 0x72u : 0x62u) + hi * 8u + x];
                uint8_t old = 0;
                if (masked) {
                    old = (uint8_t)(prefetch >> (hi * 8u));
                    old &= f->bytes[0x2082u + x];
                    if (hi) {
                        marr = (marr + increments[increment_mode]) & 0xffffu;
                        prefetch = word_at(expected,marr);
                    }
                }
                result[hi] = (uint8_t)(old | f->bytes[0xa000u + index]);
            }
            if (mawr < 0x8000u) {
                expected[mawr * 2u] = result[0];
                expected[mawr * 2u + 1u] = result[1];
                addresses[commits] = (uint16_t)mawr;
                words[commits] = (uint16_t)(result[0] | ((uint16_t)result[1] << 8));
                ++commits;
            }
            mawr = (mawr + increments[increment_mode]) & 0xffffu;
        }
    }
    assert(theron_v1_bitmap_partial_to_vdc(vdc,&bus));
    assert(f->count == commits && !memcmp(vdc->vram,expected,65536));
    assert(!memcmp(f->addresses,addresses,commits * sizeof *addresses));
    assert(!memcmp(f->words,words,commits * sizeof *words));
    assert(vdc->ports.registers[0] == mawr && vdc->ports.registers[1] == marr);
    assert(vdc->ports.selected == 2);
    assert(f->bytes[0x2099] == (uint8_t)(dest + 8u) && f->bytes[0x209a] == dest >> 8);
    free(expected);
    free(vdc);
    free(f);
}

int main(void)
{
    for (unsigned n = 1; n <= 8; ++n)
        for (unsigned mode = 0; mode < 4; ++mode)
            for (unsigned masked = 0; masked < 2; ++masked)
                run(n,masked != 0,mode,0x12fc);
    run(8,true,0,0x7ffc);
    run(4,false,0,0xfffc);
    Fixture *f = calloc(1,sizeof *f);
    Theron_V1_VdcDevice *vdc = malloc(sizeof *vdc);
    Theron_V1_VdcDevice *before = malloc(sizeof *before);
    TheronV1BitmapBlockBus bus = {f,read_byte,write_byte,NULL};
    assert(f && vdc && before);
    theron_v1_vdc_device_init(vdc);
    memcpy(before,vdc,sizeof *before);
    assert(!theron_v1_bitmap_partial_to_vdc(vdc,&bus));
    f->bytes[0x2092] = 9;
    assert(!theron_v1_bitmap_partial_to_vdc(vdc,&bus));
    f->bytes[0x2092] = 4;
    f->bytes[0x209b] = 1;
    f->bytes[0x2022] = 0x80;
    assert(!theron_v1_bitmap_partial_to_vdc(vdc,&bus));
    assert(!memcmp(before,vdc,sizeof *before));
    assert(!f->bytes[0x2099] && !f->bytes[0x209a]);
    free(before);
    free(vdc);
    free(f);
    return 0;
}
