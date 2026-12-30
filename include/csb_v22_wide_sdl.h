#ifndef FIRESTAFF_CSB_V22_WIDE_SDL_H
#define FIRESTAFF_CSB_V22_WIDE_SDL_H

#include <SDL3/SDL.h>
#include "csb_v22_wide_hud.h"

/* A producer reads its current world texture into top-left RGBA rows only
 * when a capture is requested. It must remain alive until reset or the
 * next compose call. The callback owns any GL context switching. */
typedef int (*CSB_V22_WideCapture)(void *context, uint8_t *pixels,
                                   size_t size, int stride);

typedef struct CSB_V22_WideSDL {
    SDL_Renderer *renderer; /* Borrowed, must outlive reset. */
    SDL_Texture *world, *hud;
    unsigned int world_name;
    CSB_V22_WideHud layout;
    uint8_t hud_rgba[320 * 200 * 4];
    uint8_t hud_indices[320 * 200], hud_palette[256][3];
    int hud_valid, hud_viewport_y;
    CSB_V22_HudPage page; /* Zero for the source page itself. */
    CSB_V22_WideCapture capture;
    void *context;
} CSB_V22_WideSDL;

/* Start with a zero-initialized object. Destroy wrappers before destroying
 * the producer's GL texture or SDL renderer, including on context loss. */
void csb_v22_wide_sdl_reset(CSB_V22_WideSDL *state);

/* Queue the full drawable world texture and the three HUD strips on a
 * borrowed SDL OpenGL renderer. The caller presents the frame. The producer
 * must use the same current GL context, flush SDL before its own GL work,
 * and provide an SDL-oriented RGBA8 GL_TEXTURE_2D of layout width/height.
 * The renderer must have no target, logical scaling, clip or custom
 * viewport. On failure the caller should clear and use its normal fallback.
 * The indexed HUD and 6-bit palette are copied for deferred capture. */
int csb_v22_wide_sdl_compose(CSB_V22_WideSDL *state, SDL_Renderer *renderer,
    unsigned int world_texture, const CSB_V22_WideHud *layout,
    const uint8_t indices[320 * 200], const uint8_t palette[256][3],
    CSB_V22_WideCapture capture, void *context);

/* As above, but draw the HUD from an enlarged page made from the same
 * indices and palette. The page must stay unchanged until the next compose
 * call or reset. A null page draws the source page. */
int csb_v22_wide_sdl_compose_page(CSB_V22_WideSDL *state, SDL_Renderer *renderer,
    unsigned int world_texture, const CSB_V22_WideHud *layout,
    const uint8_t indices[320 * 200], const uint8_t palette[256][3],
    const CSB_V22_HudPage *page, CSB_V22_WideCapture capture, void *context);

/* Read the last composed world on demand and overlay the saved source HUD.
 * Output dimensions are layout.width by layout.height, top-left RGBA8.
 * Failure can leave partial pixels in the caller's buffer. */
int csb_v22_wide_sdl_capture(CSB_V22_WideSDL *state, uint8_t *pixels,
                              size_t size, int stride);

#endif
