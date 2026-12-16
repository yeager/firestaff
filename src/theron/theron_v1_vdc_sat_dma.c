#include "theron_v1_vdc_sat_dma.h"

#include <string.h>

void theron_v1_vdc_satb_written(Theron_V1_VdcSatDma *dma)
{
    if (dma) dma->pending = true;
}

Theron_V1_VdcSatResult theron_v1_vdc_sat_dma_vblank(
    Theron_V1_VdcSatDma *dma, const Theron_V1_VdcWriteTransport *transport,
    const uint8_t vram[THERON_V1_VDC_VRAM_BYTES], uint8_t sat[512])
{
    uint16_t base, control;
    if (!dma || !transport || !vram || !sat) return THERON_V1_SAT_DMA_INVALID;
    control = transport->registers[0x0f];
    if (!dma->pending && !(control & 0x10u)) return THERON_V1_SAT_DMA_IDLE;
    base = transport->registers[0x13];
    if (base > THERON_V1_VDC_VRAM_WORDS - 256u)
        return THERON_V1_SAT_DMA_INVALID;
    memcpy(sat, vram + (size_t)base * 2u, 512u);
    dma->pending = false;
    dma->scanlines_to_completion = 2u;
    return THERON_V1_SAT_DMA_COPIED;
}

void theron_v1_vdc_sat_dma_scanline(Theron_V1_VdcSatDma *dma, uint16_t dcr)
{
    if (!dma || !dma->scanlines_to_completion) return;
    if (--dma->scanlines_to_completion == 0u && (dcr & 1u))
        dma->irq_pending = true;
}
