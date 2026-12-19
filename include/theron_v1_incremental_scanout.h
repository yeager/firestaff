#ifndef THERON_V1_INCREMENTAL_SCANOUT_H
#define THERON_V1_INCREMENTAL_SCANOUT_H
#include "theron_v1_host_scene_scan.h"
#include "theron_v1_host_line_clock.h"

/* Zero initialize. Borrow all input storage and live devices until finish
 * or abort. Bind the host line clock with theron_v1_incremental_scanout_event
 * and this object as its callback/context, then begin at frame origin. */
typedef struct {
    TheronV1HostScanout input;
    TheronV1HostLineClock *line;
    TheronV1HostScanCallback callback;
    void *context;
    TheronV1VceScanFrame frame;
    uint16_t timing[5];
    /* Visible physical lines 18..249, and active row origins. */
    uint32_t border[232];
    int projection_x, projection_y, projection_width;
    unsigned projection_dot;
    uint8_t active_control;
    bool started, active, failed, in_callback, suppressed;
    bool draw_pending, draw_burst;
    unsigned draw_line, draw_counter;
    uint64_t first_line, lines;
    uint8_t *original_fb;
    int original_w, original_h, original_stride;
} TheronV1IncrementalScanout;

bool theron_v1_incremental_scanout_begin(TheronV1IncrementalScanout *,
    const TheronV1HostScanout *,TheronV1HostLineClock *,
    TheronV1HostScanCallback,void *context);
/* Host line callback. Projected scanout samples at the horizontal draw
 * phase. Other scanout samples at LINE_STARTED. The forwarded callback
 * must not mutate the viewport, scanout state, or advance the line clock. */
bool theron_v1_incremental_scanout_event(void *,TheronV1HostScanEvent,
    unsigned line,int flags);
/* Call after the line clock reports FRAME, before next_frame. Publication
 * is atomic. An incomplete/failed frame never changes the viewport. */
bool theron_v1_incremental_scanout_finish(TheronV1IncrementalScanout *);
/* Discard staging state after failure or cancellation. Does not rewind
 * hardware or the line clock. Rejected during a callback. */
bool theron_v1_incremental_scanout_abort(TheronV1IncrementalScanout *);
#endif
