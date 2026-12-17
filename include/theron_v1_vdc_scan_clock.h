#ifndef THERON_V1_VDC_SCAN_CLOCK_H
#define THERON_V1_VDC_SCAN_CLOCK_H

#include "theron_v1_vdc_device.h"

/* The host supplies actual frame and scanline boundaries. Timing registers
 * are sampled at frame start, while SATB and DCR are sampled at VBlank. */
typedef struct {
    unsigned line, display_counter, display_wrap, vblank_counter;
    unsigned display_start_counter, display_height;
    bool active, line_started;
} Theron_V1_VdcScanClock;

enum {
    THERON_V1_SCAN_INVALID = -1,
    THERON_V1_SCAN_NONE = 0,
    THERON_V1_SCAN_VBLANK = 1,
    THERON_V1_SCAN_SAT_COPIED = 2,
    THERON_V1_SCAN_SAT_IRQ = 4
};

/* Zero initialize. Start at physical frame counter zero, between frames.
 * Keep the same caller-owned device throughout the frame. */
bool theron_v1_vdc_scan_frame_begin(Theron_V1_VdcScanClock *clock,
    const Theron_V1_VdcDevice *vdc);

/* Call at each scanline start, after any applicable VRAM DMA work.
 * VBlank copies SAT and reports the boundary. The caller owns VBlank
 * status and IRQ timing. Invalid SAT ranges are rejected. */
int theron_v1_vdc_scan_line_begin(Theron_V1_VdcScanClock *clock,
    Theron_V1_VdcDevice *vdc);

/* Call after CPU work for that line with the current VCE control byte.
 * Bit 2 selects the modulus of the physical line counter at this boundary.
 * SAT completion is reported as an event. The caller owns IRQ delivery
 * and acknowledgement. */
int theron_v1_vdc_scan_line_end(Theron_V1_VdcScanClock *clock,
    Theron_V1_VdcDevice *vdc, uint8_t vce_control);

#endif
