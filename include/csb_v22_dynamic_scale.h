#ifndef FIRESTAFF_CSB_V22_DYNAMIC_SCALE_H
#define FIRESTAFF_CSB_V22_DYNAMIC_SCALE_H
#include <string.h>
#include <stdint.h>

/* A fixed percentage takes precedence. Automatic scaling is the default
 * when the host can measure GPU time. */
static inline int csb_v22_dynamic_scale_requested(const char *mode,
                                                    const char *fixed)
{
    return (!fixed || !*fixed) && (!mode || !*mode || !strcmp(mode, "1"));
}

/* Measure completed scene draws, including the synchronous GPU readback.
 * Thirty-frame windows and a cooldown limit framebuffer reallocations. */
typedef struct CSB_V22_DynamicScale {
    int level, samples, cooldown, enabled;
    double elapsed_ms;
} CSB_V22_DynamicScale;

static inline float csb_v22_dynamic_scale_value(int level)
{
    static const float scales[] = {1.0f, 0.85f, 0.70f, 0.55f};
    return scales[level < 0 ? 0 : level > 3 ? 3 : level];
}

/* Start large displays below native resolution to avoid allocating a full
 * set of oversized HDR and history buffers before the first timing sample.
 * The controller can recover resolution on faster hardware. */
static inline int csb_v22_dynamic_scale_initial_level(int width, int height)
{
    if (width <= 0 || height <= 0) return 0;
    int64_t pixels = (int64_t)width * height;
    if (pixels > (int64_t)3840 * 2160) return 3;
    if (pixels > (int64_t)1920 * 1080) return 2;
    return 0;
}

static inline void csb_v22_dynamic_scale_init(
    CSB_V22_DynamicScale *state, int enabled)
{
    state->level = state->samples = state->cooldown = 0;
    state->elapsed_ms = 0.0;
    state->enabled = !!enabled;
}

/* Return the proposed level, or -1 when no allocation is needed.
 * The caller commits the level only after a successful resize. */
static inline int csb_v22_dynamic_scale_observe(
    CSB_V22_DynamicScale *state, double elapsed_ms)
{
    int next = state->level;
    if (!state->enabled || !(elapsed_ms > 0.0 && elapsed_ms < 1000.0)) return -1;
    if (state->cooldown > 0) { --state->cooldown; return -1; }
    /* A single loading or scheduling stall should not dominate a window. */
    state->elapsed_ms += elapsed_ms > 50.0 ? 50.0 : elapsed_ms;
    if (++state->samples < 30) return -1;
    double average = state->elapsed_ms / state->samples;
    state->samples = 0;
    state->elapsed_ms = 0.0;
    if (average > 20.0 && next < 3) ++next;
    if (average < 12.0 && next > 0) --next;
    return next == state->level ? -1 : next;
}

static inline void csb_v22_dynamic_scale_commit(
    CSB_V22_DynamicScale *state, int level, int success)
{
    if (!success || level < 0 || level > 3) {
        state->enabled = 0;
        return;
    }
    state->level = level;
    state->cooldown = 120;
}

/* Timer failure leaves a fixed scale. Preserve the actual level if the
 * fallback allocation failed. */
static inline void csb_v22_dynamic_scale_fallback(
    CSB_V22_DynamicScale *state, int resized)
{
    if (resized) state->level = 2;
    state->enabled = 0;
    state->samples = state->cooldown = 0;
    state->elapsed_ms = 0.0;
}

#endif
