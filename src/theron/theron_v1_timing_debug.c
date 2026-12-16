#include "theron_v1_timing_debug.h"

#include <stdio.h>

bool theron_v1_format_host_idle_timing(char *out, size_t capacity,
    int host_tick, const TheronV1SceneClock *source,
    const TheronV1VdcDisplayClock *display)
{
    char source_text[80], display_text[96];
    int written;

    if (!out || !capacity) return false;
    if (source) {
        (void)snprintf(source_text, sizeof source_text,
            "phase=%u,timer=%u,irq_stage=%u", (unsigned)source->phase,
            (unsigned)source->timer_28b7, (unsigned)source->irq.stage);
    } else {
        (void)snprintf(source_text, sizeof source_text, "unbound");
    }
    if (display) {
        (void)snprintf(display_text, sizeof display_text,
            "line=%u,active=%u,status=%u,irq=%u", display->scan.line,
            (unsigned)display->scan.active, (unsigned)display->status,
            (unsigned)display->irq_asserted);
    } else {
        (void)snprintf(display_text, sizeof display_text, "unbound");
    }
    written = snprintf(out, capacity,
        "THERON timing host_idle_tick=%d source_clock=%s vdc_clock=%s",
        host_tick, source_text, display_text);
    if (written < 0 || (size_t)written >= capacity) {
        out[0] = '\0';
        return false;
    }
    return true;
}
