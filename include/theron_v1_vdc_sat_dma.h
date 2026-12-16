#ifndef THERON_V1_VDC_SAT_DMA_H
#define THERON_V1_VDC_SAT_DMA_H

#include "theron_v1_vdc_write_transport.h"

/* SAT transfer state. The caller owns the 512-byte SAT and VBlank timing. */
typedef struct {
    bool pending;
    unsigned int scanlines_to_completion;
    bool irq_pending;
} Theron_V1_VdcSatDma;

typedef enum {
    THERON_V1_SAT_DMA_INVALID = -1,
    THERON_V1_SAT_DMA_IDLE = 0,
    THERON_V1_SAT_DMA_COPIED = 1
} Theron_V1_VdcSatResult;

/* Notify after either byte of SATB ($13) is written. */
void theron_v1_vdc_satb_written(Theron_V1_VdcSatDma *dma);

/* Call at the VBlank transfer boundary. DCR bit 4 requests every frame.
 * Unmapped source ranges are rejected without changing the state or SAT. */
Theron_V1_VdcSatResult theron_v1_vdc_sat_dma_vblank(
    Theron_V1_VdcSatDma *dma, const Theron_V1_VdcWriteTransport *transport,
    const uint8_t vram[THERON_V1_VDC_VRAM_BYTES], uint8_t sat[512]);

/* Call at each source scanline completion boundary. DCR bit 0 enables IRQ. */
void theron_v1_vdc_sat_dma_scanline(Theron_V1_VdcSatDma *dma, uint16_t dcr);

#endif
