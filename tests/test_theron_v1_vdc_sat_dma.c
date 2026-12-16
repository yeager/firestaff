#include "theron_v1_vdc_sat_dma.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint8_t vram[65536], sat[512];

int main(int argc, char **argv)
{
    Theron_V1_VdcWriteTransport t = {{0}, 0, 0};
    Theron_V1_VdcSatDma d = {0};
    for (unsigned i = 0; i < sizeof(vram); ++i) vram[i] = (uint8_t)(i ^ (i >> 8));
    t.registers[0x13] = 0x7f00;
    t.registers[0x0f] = 1;
    assert(theron_v1_vdc_sat_dma_vblank(&d, &t, vram, sat) == THERON_V1_SAT_DMA_IDLE);
    theron_v1_vdc_satb_written(&d);
    assert(theron_v1_vdc_sat_dma_vblank(&d, &t, vram, sat) == THERON_V1_SAT_DMA_COPIED);
    assert(!d.pending && d.scanlines_to_completion == 2);
    assert(!memcmp(sat, vram + 0xfe00, sizeof(sat)));
    theron_v1_vdc_sat_dma_scanline(&d, 1);
    assert(!d.irq_pending);
    theron_v1_vdc_sat_dma_scanline(&d, 1);
    assert(d.irq_pending);
    d.irq_pending = false;
    t.registers[0x0f] = 0x10;
    t.registers[0x13] = 0;
    assert(theron_v1_vdc_sat_dma_vblank(&d, &t, vram, sat) == THERON_V1_SAT_DMA_COPIED);
    assert(!memcmp(sat, vram, sizeof(sat)));
    theron_v1_vdc_sat_dma_scanline(&d, 0);
    theron_v1_vdc_sat_dma_scanline(&d, 0);
    assert(!d.irq_pending);
    t.registers[0x13] = 0x7f01;
    theron_v1_vdc_satb_written(&d);
    assert(theron_v1_vdc_sat_dma_vblank(&d, &t, vram, sat) == THERON_V1_SAT_DMA_INVALID);
    assert(d.pending && !d.scanlines_to_completion);
    if (argc != 1) {
        uint8_t expected[512];
        FILE *vf, *sf;
        assert(argc == 3);
        vf = fopen(argv[1], "rb");
        sf = fopen(argv[2], "rb");
        assert(vf && sf);
        assert(fread(vram, 1, sizeof(vram), vf) == sizeof(vram) && fgetc(vf) == EOF);
        assert(fread(expected, 1, sizeof(expected), sf) == sizeof(expected) && fgetc(sf) == EOF);
        fclose(vf);
        fclose(sf);
        t.registers[0x13] = 0x7f00;
        t.registers[0x0f] = 0;
        theron_v1_vdc_satb_written(&d);
        assert(theron_v1_vdc_sat_dma_vblank(&d, &t, vram, sat) == THERON_V1_SAT_DMA_COPIED);
        assert(!memcmp(sat, expected, sizeof(sat)));
        puts("PASS: captured SAT matches VRAM transfer at $7F00");
    }
    puts("PASS: VDC SAT DMA");
    return 0;
}
