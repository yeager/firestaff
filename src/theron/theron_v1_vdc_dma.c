#include "theron_v1_vdc_dma.h"

void theron_v1_vdc_dma_begin(Theron_V1_VdcDma *dma)
{
    if (!dma) return;
    *dma = (Theron_V1_VdcDma){.running = true};
}

bool theron_v1_vdc_dma_write_port(
    Theron_V1_VdcWriteTransport *transport, Theron_V1_VdcDma *dma,
    uint8_t vram[THERON_V1_VDC_VRAM_BYTES], uint8_t port, uint8_t value,
    uint16_t *committed_address)
{
    bool start, committed;
    if (!transport || !dma || !vram) return false;
    start = transport->selected == 0x12u && (port & 3u) == 3u;
    committed = theron_v1_vdc_write_port(transport, vram, port, value,
                                         committed_address);
    if (start) theron_v1_vdc_dma_begin(dma);
    return committed;
}

Theron_V1_VdcDmaStep theron_v1_vdc_dma_cycle(
    Theron_V1_VdcWriteTransport *transport, Theron_V1_VdcDma *dma,
    uint8_t vram[THERON_V1_VDC_VRAM_BYTES])
{
    uint16_t *r;
    uint16_t source, destination, control;
    if (!transport || !dma || !vram) return THERON_V1_DMA_INVALID;
    if (!dma->running) return THERON_V1_DMA_IDLE;
    r = transport->registers;
    source = r[0x10];
    destination = r[0x11];
    control = r[0x0f];
    if (!dma->write_phase) {
        if (source >= THERON_V1_VDC_VRAM_WORDS) return THERON_V1_DMA_INVALID;
        dma->read_buffer = (uint16_t)vram[2u * source] |
                           ((uint16_t)vram[2u * source + 1u] << 8u);
        dma->write_phase = true;
        return THERON_V1_DMA_READ;
    }
    if (destination < THERON_V1_VDC_VRAM_WORDS) {
        vram[2u * destination] = (uint8_t)dma->read_buffer;
        vram[2u * destination + 1u] = (uint8_t)(dma->read_buffer >> 8u);
    }
    r[0x10] = (uint16_t)(source + ((control & 4u) ? -1 : 1));
    r[0x11] = (uint16_t)(destination + ((control & 8u) ? -1 : 1));
    r[0x12] = (uint16_t)(r[0x12] - 1u);
    if (r[0x12] == 0xffffu) {
        dma->running = false;
        dma->irq_pending = (control & 2u) != 0u;
        return THERON_V1_DMA_COMPLETE;
    }
    dma->write_phase = false;
    return THERON_V1_DMA_WRITE;
}
