#ifndef THERON_V1_VDC_DEVICE_H
#define THERON_V1_VDC_DEVICE_H

#include "theron_v1_vdc_dma.h"
#include "theron_v1_vdc_sat_dma.h"
#include "theron_v1_vdc_vrr.h"
#include <stddef.h>

/* Observes CPU VWR commits after the word is stored. The callback must not
 * mutate the device. DMA commits use the separate DMA cycle interface. */
typedef void (*Theron_V1_VdcVwrObserver)(void *context, uint16_t address,
                                         uint16_t word);

typedef struct {
    Theron_V1_VdcWriteTransport ports;
    Theron_V1_VdcDma dma;
    Theron_V1_VdcSatDma sat_dma;
    Theron_V1_VdcVrr vrr;
    uint8_t vram[THERON_V1_VDC_VRAM_BYTES];
    uint8_t sat[512];
    Theron_V1_VdcVwrObserver vwr_observer;
    void *vwr_observer_context;
    /* Words whose firmware-owned contents were deliberately omitted. */
    uint8_t unavailable[THERON_V1_VDC_VRAM_WORDS / 8u];
    unsigned unavailable_words;
    bool vwr_low_unavailable;
    /* HuC6270 internal background Y counter, reloaded on either BYR byte. */
    uint32_t background_y_counter;
} Theron_V1_VdcDevice;

/* Initialize a cleared device. The host schedules DMA, VBlank and scanline
 * boundaries explicitly and owns interrupt acknowledgement. */
bool theron_v1_vdc_device_mark_unavailable(Theron_V1_VdcDevice *,unsigned first,unsigned count);
bool theron_v1_vdc_device_range_available(const Theron_V1_VdcDevice *,unsigned first,unsigned count);
void theron_v1_vdc_device_init(Theron_V1_VdcDevice *device);
void theron_v1_vdc_device_set_vwr_observer(Theron_V1_VdcDevice *device,
    Theron_V1_VdcVwrObserver observer, void *context);
bool theron_v1_vdc_device_write(Theron_V1_VdcDevice *device, uint8_t port,
                                 uint8_t value, uint16_t *address);
bool theron_v1_vdc_device_read_vrr(Theron_V1_VdcDevice *device,
                                    uint8_t port, uint8_t *value);
Theron_V1_VdcDmaStep theron_v1_vdc_device_dma_cycle(Theron_V1_VdcDevice *device);
/* Drain a pending VRAM DMA before a mapped CPU VWR commit, as PCE Fast does.
 * Returns false if a DMA read requires unavailable or unmapped VRAM. */
bool theron_v1_vdc_device_finish_dma(Theron_V1_VdcDevice *device);
Theron_V1_VdcSatResult theron_v1_vdc_device_vblank(Theron_V1_VdcDevice *device);
void theron_v1_vdc_device_scanline_end(Theron_V1_VdcDevice *device);

/* Render one indexed scanline. Scroll values are the caller's current
 * background offsets. The caller owns display timing and output storage. */
bool theron_v1_vdc_device_render_line(const Theron_V1_VdcDevice *device,
    unsigned int y, uint16_t scroll_x, uint16_t scroll_y,
    unsigned int width, uint16_t *pixels);

/* Render a stable device snapshot to indexed VCE addresses. The caller
 * supplies the visible dimensions, scroll and output stride in pixels.
 * The device is unchanged. No display timing or palette conversion is run. */
bool theron_v1_vdc_device_render_frame(const Theron_V1_VdcDevice *device,
    uint16_t scroll_x, uint16_t scroll_y, unsigned int width,
    unsigned int height, uint16_t *pixels, size_t stride, size_t pixel_count);

#endif
