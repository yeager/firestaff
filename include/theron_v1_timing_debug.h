#ifndef THERON_V1_TIMING_DEBUG_H
#define THERON_V1_TIMING_DEBUG_H

#include <stddef.h>
#include "theron_v1_scene_clock_source.h"
#include "theron_v1_vdc_display_clock.h"

/* Format a host idle tick receipt. NULL clocks mean the host has not bound
 * those source clocks. This observes state only and never advances time.
 * Returns false on invalid output or truncation. */
bool theron_v1_format_host_idle_timing(char *out, size_t capacity,
    int host_tick, const TheronV1SceneClock *source,
    const TheronV1VdcDisplayClock *display);
#endif
