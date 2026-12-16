#include "theron_v1_vdc_dma.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint8_t vram[65536];

int main(void)
{
    Theron_V1_VdcWriteTransport t = {{0}, 0, 0};
    Theron_V1_VdcDma d = {0};
    assert(!theron_v1_vdc_dma_write_port(&t, &d, vram, 0, 0x12, NULL));
    assert(!theron_v1_vdc_dma_write_port(&t, &d, vram, 2, 1, NULL));
    assert(!d.running && t.registers[0x12] == 1);
    assert(!theron_v1_vdc_dma_write_port(&t, &d, vram, 3, 0, NULL));
    assert(d.running && t.registers[0x12] == 1);
    d = (Theron_V1_VdcDma){0};
    vram[2] = 0x34; vram[3] = 0x12;
    t.registers[0x10] = 1;
    t.registers[0x11] = 2;
    t.registers[0x12] = 1;
    t.registers[0x0f] = 2;
    assert(theron_v1_vdc_dma_cycle(&t, &d, vram) == THERON_V1_DMA_IDLE);
    theron_v1_vdc_dma_begin(&d);
    assert(theron_v1_vdc_dma_cycle(&t, &d, vram) == THERON_V1_DMA_READ);
    assert(theron_v1_vdc_dma_cycle(&t, &d, vram) == THERON_V1_DMA_WRITE);
    /* The next source overlaps the preceding destination. */
    assert(theron_v1_vdc_dma_cycle(&t, &d, vram) == THERON_V1_DMA_READ);
    assert(theron_v1_vdc_dma_cycle(&t, &d, vram) == THERON_V1_DMA_COMPLETE);
    assert(vram[4] == 0x34 && vram[6] == 0x34 && vram[7] == 0x12);
    assert(t.registers[0x10] == 3 && t.registers[0x11] == 4);
    assert(t.registers[0x12] == 0xffff && d.irq_pending && !d.running);

    memset(vram, 0, sizeof(vram));
    vram[8] = 0xa5;
    t.registers[0x10] = 4;
    t.registers[0x11] = 7;
    t.registers[0x12] = 0;
    t.registers[0x0f] = 12;
    theron_v1_vdc_dma_begin(&d);
    assert(theron_v1_vdc_dma_cycle(&t, &d, vram) == THERON_V1_DMA_READ);
    assert(theron_v1_vdc_dma_cycle(&t, &d, vram) == THERON_V1_DMA_COMPLETE);
    assert(vram[14] == 0xa5 && t.registers[0x10] == 3 && t.registers[0x11] == 6);
    assert(!d.irq_pending);

    t.registers[0x10] = 0x8000;
    theron_v1_vdc_dma_begin(&d);
    assert(theron_v1_vdc_dma_cycle(&t, &d, vram) == THERON_V1_DMA_INVALID);
    assert(d.running && !d.write_phase);
    t.registers[0x10] = 4;
    t.registers[0x11] = 0x8000;
    t.registers[0x12] = 0;
    assert(theron_v1_vdc_dma_cycle(&t, &d, vram) == THERON_V1_DMA_READ);
    assert(theron_v1_vdc_dma_cycle(&t, &d, vram) == THERON_V1_DMA_COMPLETE);
    assert(t.registers[0x11] == 0x7fff);
    puts("PASS: VDC DMA cycles");
    return 0;
}
