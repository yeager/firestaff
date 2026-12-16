#include "theron_v1_host_scan_frame.h"

bool theron_v1_host_scan_frame(TheronV1VdcDisplayClock *clock,
    Theron_V1_VdcDevice *device, const uint8_t *vce_control,
    TheronV1HostScanCallback callback, void *context)
{
    if (!vce_control || !callback ||
        !theron_v1_vdc_display_frame_begin(clock, device)) return false;
    /* A 263-to-262 switch at line 262 skips zero and requires another
     * 261 lines. Repeated changes can avoid zero indefinitely. */
    for (unsigned count = 0; count < 524u; ++count) {
        unsigned line = clock->scan.line;
        if (!callback(context, THERON_HOST_SCAN_BEFORE_LINE, line, 0))
            return false;
        int event = theron_v1_vdc_display_line_begin(clock);
        if (event < 0 ||
            !callback(context, THERON_HOST_SCAN_LINE_STARTED, line, event))
            return false;
        if (event & THERON_V1_SCAN_VBLANK) {
            if (!theron_v1_vdc_display_vblank_sample(clock) ||
                !callback(context, THERON_HOST_SCAN_VBLANK_SAMPLED, line, event) ||
                !theron_v1_vdc_display_vblank_commit(clock) ||
                !callback(context, THERON_HOST_SCAN_VBLANK_COMMITTED, line, event))
                return false;
        }
        if (!callback(context, THERON_HOST_SCAN_BEFORE_LINE_END, line, event))
            return false;
        event = theron_v1_vdc_display_line_end(clock, *vce_control);
        if (event < 0) return false;
        if ((event & THERON_V1_SCAN_SAT_IRQ) &&
            !callback(context, THERON_HOST_SCAN_SAT_IRQ, line, event))
            return false;
        if (!clock->scan.active) return true;
    }
    return false;
}
