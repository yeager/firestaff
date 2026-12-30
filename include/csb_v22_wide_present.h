#ifndef FIRESTAFF_CSB_V22_WIDE_PRESENT_H
#define FIRESTAFF_CSB_V22_WIDE_PRESENT_H

#include "csb_v22_wide_pointer.h"
#include "csb_v22_wide_sdl.h"

/* A single coordinate contract for rendering, HUD composition and input.
 * The world fills the drawable; the source HUD strips cover their regions.
 * The projection is calibrated for the final drawable aspect even when
 * rendering at a lower resolution. */
typedef struct CSB_V22_WideFrame {
    CSB_V22_WideHud hud;
    CSB_V22_PickViewport world;
    int render_width, render_height, render_percent;
    float projection[16];
} CSB_V22_WideFrame;

/* Source aperture must be at (0,31) or (0,33), with size 224x136.
 * Percent is 50..100. Reject unsupported geometry without changing output. */
int csb_v22_wide_frame_build(int drawable_width, int drawable_height,
    int source_x, int source_y, int render_percent, CSB_V22_WideFrame *output);

/* Produce an SDL-oriented full-drawable RGBA8 GL texture. For reduced
 * resolution, render using frame->render_width/height and frame->projection,
 * then upscale to the drawable size. Return zero on failure. The texture must
 * remain alive and stable for this frame geometry until the presenter is
 * reset. The caller owns all producer GL resources and the current context. */
typedef unsigned int (*CSB_V22_WideProduce)(
    void *context, const CSB_V22_WideFrame *frame);

typedef struct CSB_V22_WidePresenter {
    CSB_V22_WideSDL compositor;
    CSB_V22_WideFrame frame;
    void *context;
    int active;
} CSB_V22_WidePresenter;

/* Zero-initialize. Flushes SDL before producer GL work, then queues world
 * and source HUD. Caller owns present/clear and normal fallback on failure.
 * No source page or game state is modified. Capture is lazy and must read
 * the same final world texture, with top-left rows. Reset before destroying
 * the producer's textures, SDL renderer or GL context. */
int csb_v22_wide_present(CSB_V22_WidePresenter *presenter, SDL_Renderer *renderer,
    const CSB_V22_WideFrame *frame, const uint8_t indices[320*200],
    const uint8_t palette[256][3], CSB_V22_WideProduce produce,
    CSB_V22_WideCapture capture, void *context);

/* Optionally draw the HUD from an enlarged page, borrowed until the next
 * present call or reset. See csb_v22_wide_sdl_compose_page. */
int csb_v22_wide_present_page(CSB_V22_WidePresenter *presenter, SDL_Renderer *renderer,
    const CSB_V22_WideFrame *frame, const uint8_t indices[320*200],
    const uint8_t palette[256][3],
    const CSB_V22_HudPage *page, CSB_V22_WideProduce produce,
    CSB_V22_WideCapture capture, void *context);

void csb_v22_wide_present_reset(CSB_V22_WidePresenter *presenter);
int csb_v22_wide_present_capture(CSB_V22_WidePresenter *presenter,
                                  uint8_t *pixels, size_t size, int stride);
CSB_V22_PointerRoute csb_v22_wide_present_route_window(
    const CSB_V22_WidePresenter *presenter, int window_width, int window_height,
    int window_x, int window_y, CSB_V22_PointerHit *output);

/* Map HUD pixels directly and the central world aperture through the
 * source camera to the original 224x136 click coordinate system. Lateral
 * world rays outside the source aperture have no original click target. */
int csb_v22_wide_present_map_source(const CSB_V22_WidePresenter *presenter,
    int window_width, int window_height, int window_x, int window_y,
    int *source_x, int *source_y);

#endif
