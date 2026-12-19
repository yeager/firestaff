#ifndef THERON_V1_HOST_LINE_CLOCK_H
#define THERON_V1_HOST_LINE_CLOCK_H

#include "theron_v1_master_scan_clock.h"
#include "theron_v1_cd_drive.h"
#include "theron_v1_adpcm_dma.h"
#include "theron_v1_huc_timer.h"
#include "theron_v1_host_scan_frame.h"

/* Treat this owner as noncopyable while bound. The display, control byte
 * and callback context must outlive it. */
typedef struct {
    TheronV1MasterScanClock master;
    TheronV1VdcDisplayClock *display;
    const uint8_t *vce_control;
    TheronV1HostScanCallback callback;
    void *context;
    bool bound, busy, faulted, between_frames;
    /* Used only by incremental projected scanout. */
    bool draw_phase_enabled, draw_pending;
    /* 0 idle, 1 awaiting draw, 2 awaiting IRQ commit, 3 awaiting line end. */
    unsigned vblank_stage, vblank_line;
    int vblank_event;
    uint16_t draw_phase, vblank_commit_phase;
    TheronV1CdDrive *cd;
    TheronV1HucTimer *timer;
    TheronV1AdpcmDma *adpcm_dma;
} TheronV1HostLineClock;

typedef enum {
    THERON_HOST_LINE_CLOCK_INVALID=-1,
    THERON_HOST_LINE_CLOCK_FAILED=-2,
    THERON_HOST_LINE_CLOCK_ADVANCED=0,
    THERON_HOST_LINE_CLOCK_FRAME
} TheronV1HostLineClockResult;

/* Bind an already begun display frame before its next line. Supply the
 * actual horizontal phase and number of completed physical lines. */
bool theron_v1_host_line_clock_bind(TheronV1HostLineClock *owner,
    TheronV1VdcDisplayClock *display,const uint8_t *vce_control,
    uint16_t phase,uint64_t completed_lines,TheronV1HostScanCallback callback,
    void *context);

/* Attach a live CD bus at the same master epoch. The drive is borrowed
 * and must not be advanced independently while attached. */
bool theron_v1_host_line_clock_attach_cd(TheronV1HostLineClock *,TheronV1CdDrive *);

/* Attach a live timer at the current clock epoch. The timer is borrowed and
 * must only be advanced by this clock while attached. */
bool theron_v1_host_line_clock_attach_timer(TheronV1HostLineClock *,TheronV1HucTimer *);

/* Attach a borrowed ADPCM bus at the common CD/master epoch. */
bool theron_v1_host_line_clock_attach_adpcm_dma(TheronV1HostLineClock *,TheronV1AdpcmDma *);

/* Pure preflight for an advance, including budget and counter bounds. */
bool theron_v1_host_line_clock_can_advance(const TheronV1HostLineClock *owner,
    uint64_t master_ticks,uint64_t boundary_budget);

/* Run one existing host scan-line batch per master boundary. consumed is
 * always set to the number of master ticks advanced, including on failure.
 * A frame wrap stops early; the caller explicitly begins the next frame.
 * Preflight errors consume zero. A callback/device failure latches faulted:
 * device progress may be partial, and the owner must be discarded or rebuilt.
 * Callbacks must not advance or rebind this owner or its display clock. */
TheronV1HostLineClockResult theron_v1_host_line_clock_advance(
    TheronV1HostLineClock *owner,uint64_t master_ticks,uint64_t boundary_budget,
    uint64_t *consumed);
TheronV1HostLineClockResult theron_v1_host_line_clock_advance_cpu(
    TheronV1HostLineClock *owner,uint64_t cpu_cycles,TheronV1CpuClockSpeed speed,
    uint64_t boundary_budget,uint64_t *consumed_master_ticks);

/* Begin the next frame after FRAME, using the same display device. */
bool theron_v1_host_line_clock_next_frame(TheronV1HostLineClock *owner);
#endif
