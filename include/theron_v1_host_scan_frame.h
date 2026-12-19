#ifndef THERON_V1_HOST_SCAN_FRAME_H
#define THERON_V1_HOST_SCAN_FRAME_H

#include "theron_v1_vdc_display_clock.h"

typedef enum {
    THERON_HOST_SCAN_BEFORE_LINE,
    THERON_HOST_SCAN_LINE_STARTED,
    THERON_HOST_SCAN_VBLANK_SAMPLED,
    THERON_HOST_SCAN_VBLANK_COMMITTED,
    THERON_HOST_SCAN_BEFORE_LINE_END,
    THERON_HOST_SCAN_SAT_IRQ,
    /* Internal incremental pixel sampling event after horizontal lead-in. */
    THERON_HOST_SCAN_DRAW
} TheronV1HostScanEvent;

/* The callback owns CPU work, DMA cycles and interrupt delivery. In
 * particular, it can acknowledge status between VBlank sample and commit.
 * The line number is the physical line being processed. */
typedef bool (*TheronV1HostScanCallback)(void *context,
    TheronV1HostScanEvent event, unsigned line, int scan_event);

typedef enum {
    THERON_HOST_SCAN_STEP_INVALID = -1,
    THERON_HOST_SCAN_STEP_MORE = 0,
    THERON_HOST_SCAN_STEP_WRAPPED = 1
} TheronV1HostScanStep;

/* Advance one physical line of an active display clock. Begin the frame with
 * theron_v1_vdc_display_frame_begin. The callback owns CPU and DMA work,
 * interrupt delivery and live VCE changes. A failure can leave partial
 * progress. The caller must recover or discard that clock. */
TheronV1HostScanStep theron_v1_host_scan_line(TheronV1VdcDisplayClock *clock,
    const uint8_t *vce_control, TheronV1HostScanCallback callback, void *context);

/* Advance to the next physical wrap from a between-frame boundary.
 * Read the live VCE control byte at each line end. The callback may update
 * device state through normal device operations, but must not advance the
 * scan clock itself. A limit of 524 lines bounds repeated VCE timing
 * changes that prevent wrap. Failure after frame begin leaves partial progress;
 * the caller must recover or discard that clock. No CPU timing is inferred. */
bool theron_v1_host_scan_frame(TheronV1VdcDisplayClock *clock,
    Theron_V1_VdcDevice *device, const uint8_t *vce_control,
    TheronV1HostScanCallback callback, void *context);

#endif
