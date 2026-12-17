#ifndef THERON_V1_VDC_DMA_H
#define THERON_V1_VDC_DMA_H

#include "theron_v1_vdc_write_transport.h"

/* A VRAM-to-VRAM DMA transfer. Timing and the decision to run a DMA
 * cycle belong to the caller. Register values live in the VDC transport. */
typedef struct {
    uint16_t read_buffer;
    bool running;
    bool write_phase;
    bool irq_pending;
    /* Live display clock state. Manual cycle callers may leave these zero. */
    bool started;
    unsigned master_remainder;
} Theron_V1_VdcDma;

typedef enum {
    THERON_V1_DMA_INVALID = -1,
    THERON_V1_DMA_IDLE = 0,
    THERON_V1_DMA_READ,
    THERON_V1_DMA_WRITE,
    THERON_V1_DMA_COMPLETE
} Theron_V1_VdcDmaStep;

/* Apply a CPU port write and start DMA on the high byte of LENR.
 * The return value reports a CPU VWR commit, as in write_port. */
bool theron_v1_vdc_dma_write_port(
    Theron_V1_VdcWriteTransport *transport, Theron_V1_VdcDma *dma,
    uint8_t vram[THERON_V1_VDC_VRAM_BYTES], uint8_t port, uint8_t value,
    uint16_t *committed_address);

/* Call after writing the high byte of LENR ($12). Restarts the transfer. */
void theron_v1_vdc_dma_begin(Theron_V1_VdcDma *dma);

/* Execute one read or write cycle. An unmapped source is unsupported and
 * leaves state unchanged. Unmapped destinations consume a cycle without
 * writing VRAM. COMPLETE includes the final write cycle. */
Theron_V1_VdcDmaStep theron_v1_vdc_dma_cycle(
    Theron_V1_VdcWriteTransport *transport, Theron_V1_VdcDma *dma,
    uint8_t vram[THERON_V1_VDC_VRAM_BYTES]);

#endif
