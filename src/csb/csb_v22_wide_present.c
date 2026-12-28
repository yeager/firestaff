#include "csb_v22_wide_present.h"
#include "csb_v22_source_projection.h"

#include <stdint.h>
#include <string.h>

int csb_v22_wide_frame_build(int width, int height, int source_x, int source_y,
                              int percent, CSB_V22_WideFrame *output)
{
    CSB_V22_WideFrame next = {0};
    if (!output || source_x != 0 || percent < 50 || percent > 100 ||
        !csb_v22_wide_hud_layout(width, height, source_y, &next.hud) ||
        !csb_v22_source_projection(width, height, next.projection)) return 0;
    next.world = (CSB_V22_PickViewport){0, 0, width, height};
    next.render_percent = percent;
    next.render_width = (int)(((int64_t)width * percent + 99) / 100);
    next.render_height = (int)(((int64_t)height * percent + 99) / 100);
    /* The wide scene also requires at least a 16:10 aspect. */
    if ((int64_t)next.render_width * 5 < (int64_t)next.render_height * 8)
        next.render_width = (next.render_height * 8 + 4) / 5;
    /* Independent rounding must not exceed the wide scene's 32:9 bound. */
    if ((int64_t)next.render_width * 9 > (int64_t)next.render_height * 32)
        next.render_height = (next.render_width * 9 + 31) / 32;
    *output = next;
    return 1;
}

static int valid_frame(const CSB_V22_WideFrame *frame)
{
    CSB_V22_WideFrame expected;
    if (!frame || !csb_v22_wide_frame_build(frame->hud.width, frame->hud.height,
            0, frame->hud.source[0].height, frame->render_percent, &expected))
        return 0;
    return !memcmp(&expected.hud, &frame->hud, sizeof(expected.hud)) &&
        !memcmp(&expected.world, &frame->world, sizeof(expected.world)) &&
        expected.render_width == frame->render_width &&
        expected.render_height == frame->render_height &&
        !memcmp(expected.projection, frame->projection, sizeof(expected.projection));
}

void csb_v22_wide_present_reset(CSB_V22_WidePresenter *presenter)
{
    if (!presenter) return;
    csb_v22_wide_sdl_reset(&presenter->compositor);
    memset(presenter, 0, sizeof(*presenter));
}

int csb_v22_wide_present(CSB_V22_WidePresenter *presenter, SDL_Renderer *renderer,
    const CSB_V22_WideFrame *frame, const uint8_t indices[320*200],
    const uint8_t palette[256][3], CSB_V22_WideProduce produce,
    CSB_V22_WideCapture capture, void *context)
{
    unsigned int texture;
    if (!presenter) return 0;
    if (!renderer || !indices || !palette || !produce || !capture ||
        !valid_frame(frame) || !SDL_GetRenderWindow(renderer) ||
        SDL_GL_GetCurrentWindow() != SDL_GetRenderWindow(renderer) ||
        !SDL_GL_GetCurrentContext()) goto fail;
    /* Release SDL's borrowed texture wrapper before the producer can resize
     * or replace its storage. The producer owns the underlying GL name. */
    if (presenter->compositor.renderer != renderer || presenter->context != context ||
        (presenter->active &&
         (presenter->frame.hud.width != frame->hud.width ||
          presenter->frame.hud.height != frame->hud.height ||
          presenter->frame.render_width != frame->render_width ||
          presenter->frame.render_height != frame->render_height)))
        csb_v22_wide_present_reset(presenter);
    presenter->active = 0;
    if (!SDL_FlushRenderer(renderer)) goto fail;
    texture = produce(context, frame);
    if (!texture || !csb_v22_wide_sdl_compose(&presenter->compositor, renderer,
            texture, &frame->hud, indices, palette, capture, context)) goto fail;
    presenter->frame = *frame;
    presenter->context = context;
    presenter->active = 1;
    return 1;
fail:
    csb_v22_wide_present_reset(presenter);
    return 0;
}

int csb_v22_wide_present_capture(CSB_V22_WidePresenter *presenter,
                                  uint8_t *pixels, size_t size, int stride)
{
    return presenter && presenter->active &&
        csb_v22_wide_sdl_capture(&presenter->compositor, pixels, size, stride);
}

CSB_V22_PointerRoute csb_v22_wide_present_route_window(
    const CSB_V22_WidePresenter *presenter, int width, int height,
    int x, int y, CSB_V22_PointerHit *output)
{
    if (!presenter || !presenter->active) return CSB_V22_POINTER_INVALID;
    return csb_v22_wide_pointer_route_window(&presenter->frame.hud,
        &presenter->frame.world, width, height, x, y,
        presenter->frame.projection, output);
}

int csb_v22_wide_present_map_source(const CSB_V22_WidePresenter *presenter,
    int window_width, int window_height, int window_x, int window_y,
    int *source_x, int *source_y)
{
    CSB_V22_PointerHit hit;
    CSB_V22_PointerRoute route;
    double nx, ny, sx, sy;
    if (!source_x || !source_y) return 0;
    route = csb_v22_wide_present_route_window(presenter, window_width,
        window_height, window_x, window_y, &hit);
    if (route == CSB_V22_POINTER_HUD) {
        *source_x = hit.source_x;
        *source_y = hit.source_y;
        return 1;
    }
    if (route != CSB_V22_POINTER_WORLD) return 0;
    /* The wide camera shares the source eye and vertical projection.
     * Undo its horizontal expansion to recover the F31 C007 coordinates. */
    nx = (2.0 * (hit.pixel_x + 0.5) / presenter->frame.hud.width - 1.0) *
        (136.0 * presenter->frame.hud.width / (224.0 * presenter->frame.hud.height));
    ny = 1.0 - 2.0 * (hit.pixel_y + 0.5) / presenter->frame.hud.height;
    sx = (nx + 1.0) * 112.0;
    sy = (1.0 - ny) * 68.0;
    if (sx < 0 || sx >= 224 || sy < 0 || sy >= 136) return 0;
    *source_x = (int)sx;
    *source_y = presenter->frame.hud.source[0].height + (int)sy;
    return 1;
}
