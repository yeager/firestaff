#include "theron_v1_vdc_write_transport.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint8_t vram[THERON_V1_VDC_VRAM_BYTES];

static void reg(Theron_V1_VdcWriteTransport *t, uint8_t n, uint16_t v) {
    assert(!theron_v1_vdc_write_port(t, vram, 0u, n, NULL));
    assert(!theron_v1_vdc_write_port(t, vram, 2u, (uint8_t)v, NULL));
    assert(!theron_v1_vdc_write_port(t, vram, 3u, (uint8_t)(v >> 8u), NULL));
}

int main(void) {
    static const unsigned increments[] = {1u, 32u, 64u, 128u};
    Theron_V1_VdcWriteTransport t;
    uint16_t address = 0u;
    for (unsigned mode = 0; mode < 4u; ++mode) {
        memset(&t, 0, sizeof(t));
        reg(&t, 5u, (uint16_t)(mode << 11u));
        reg(&t, 0u, 0x7fffu);
        assert(!theron_v1_vdc_write_port(&t, vram, 0u, 0xe2u, NULL));
        assert(!theron_v1_vdc_write_port(&t, vram, 2u, 0x34u, NULL));
        assert(theron_v1_vdc_write_port(&t, vram, 3u, 0x12u, &address));
        assert(address == 0x7fffu && vram[2u * address] == 0x34u &&
               vram[2u * address + 1u] == 0x12u);
        assert(t.registers[0] == 0x7fffu + increments[mode]);
        assert(!theron_v1_vdc_write_port(&t, vram, 3u, 0x56u, &address));
        assert(t.registers[0] == 0x7fffu + 2u * increments[mode]);
        reg(&t, 0u, 0xffffu);
        assert(!theron_v1_vdc_write_port(&t, vram, 0u, 2u, NULL));
        assert(!theron_v1_vdc_write_port(&t, vram, 2u, 0x34u, NULL));
        assert(!theron_v1_vdc_write_port(&t, vram, 3u, 0x12u, NULL));
        assert(t.registers[0] == (uint16_t)(0xffffu + increments[mode]));
        assert(theron_v1_vdc_write_port(&t, vram, 3u, 0x56u, &address));
        assert(address == (uint16_t)(0xffffu + increments[mode]));
        assert(vram[2u * address] == 0x34u && vram[2u * address + 1u] == 0x56u);
        assert(!theron_v1_vdc_write_port(&t, vram, 1u, 0xffu, NULL));
    }
    assert(!theron_v1_vdc_write_port(NULL, vram, 0u, 0u, NULL));
    assert(!theron_v1_vdc_write_port(&t, NULL, 0u, 0u, NULL));
    puts("PASS: theron_v1_vdc_write_transport");
    return 0;
}
