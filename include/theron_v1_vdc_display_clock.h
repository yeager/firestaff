#ifndef THERON_V1_VDC_DISPLAY_CLOCK_H
#define THERON_V1_VDC_DISPLAY_CLOCK_H
#include "theron_v1_vdc_scan_clock.h"

/* Zero initialize and bind to one device. This owns the VBlank/SAT
 * interrupt status bits for scanline events. Other VDC interrupt
 * sources, CPU masking, and host time remain caller owned. */
typedef struct {
    Theron_V1_VdcScanClock scan;
    Theron_V1_VdcDevice *device;
    uint8_t status, vblank_phase;
    /* RCRCount survives physical frame boundaries until VDW starts. */
    unsigned raster_count;
    bool irq_asserted, raster_count_valid, dma_burst;
    /* Background Y latched for the current display line. */
    uint16_t background_y_offset;
    /* Projected host scans latch BG_Y at the horizontal draw phase.
     * Standalone line scans retain their immediate latch behavior. */
    bool defer_background_latch, background_latch_pending, background_latch_first;
} TheronV1VdcDisplayClock;

bool theron_v1_vdc_display_frame_begin(TheronV1VdcDisplayClock *clock,
    Theron_V1_VdcDevice *device);
int theron_v1_vdc_display_line_begin(TheronV1VdcDisplayClock *clock);
/* Live VCE dot clock determines the horizontally visible sprite range. */
int theron_v1_vdc_display_line_begin_control(TheronV1VdcDisplayClock *clock,
    uint8_t vce_control);
/* Complete a deferred HDS latch before sampling the scanout. */
bool theron_v1_vdc_display_latch_background(TheronV1VdcDisplayClock *clock);
/* True at the beginning of an enabled active display period, after
 * line_begin and before CPU work for that line. Timing is frame-latched.
 * A changed live VDW is outside the bounded frame-snapshot path. */
bool theron_v1_vdc_display_at_start(const TheronV1VdcDisplayClock *clock);
/* After lead-in CPU work on a VBlank line, sample CR bit 3. This
 * latches VDCS_VD when enabled. The caller then runs the two CPU
 * cycles before the VDC IRQ assertion point. */
bool theron_v1_vdc_display_vblank_sample(TheronV1VdcDisplayClock *clock);
/* Assert the modeled VDC IRQ line if VD remains latched. A status
 * read during the intervening cycles can acknowledge it first. */
bool theron_v1_vdc_display_vblank_commit(TheronV1VdcDisplayClock *clock);
int theron_v1_vdc_display_line_end(TheronV1VdcDisplayClock *clock,
    uint8_t live_vce_control);
/* Advance VRAM DMA during a host clock segment. The caller splits segments
 * at scanline boundaries. SAT DMA has priority. VDC dot-clock ratio follows
 * VCE control bits 0–1. Returns false for an unsupported VRAM source. */
bool theron_v1_vdc_display_dma_advance(TheronV1VdcDisplayClock *clock,
    uint64_t master_ticks, uint8_t vce_control);
/* Write a VDC port with display-owned DMA completion IRQ delivery.
 * False reports an unsupported DMA source before the CPU VWR commit. */
bool theron_v1_vdc_display_write(TheronV1VdcDisplayClock *clock,
    uint8_t port,uint8_t value);

/* Acknowledge the modeled status bits and IRQ line. The caller routes
 * the IRQ to the CPU and supplies other VDC status sources independently. */
bool theron_v1_vdc_display_status_read(TheronV1VdcDisplayClock *clock,
    uint8_t *status);
#endif
