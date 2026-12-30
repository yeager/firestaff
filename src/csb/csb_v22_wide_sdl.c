#include "csb_v22_wide_sdl.h"

#include <string.h>

void csb_v22_wide_sdl_reset(CSB_V22_WideSDL *state)
{
    if (!state) return;
    if (state->world) SDL_DestroyTexture(state->world);
    if (state->hud) SDL_DestroyTexture(state->hud);
    memset(state, 0, sizeof(*state));
}

static int renderer_geometry(SDL_Renderer *renderer, const CSB_V22_WideHud *layout)
{
    SDL_Rect viewport;
    SDL_RendererLogicalPresentation logical;
    float sx, sy;
    int width, height, lw, lh;
    const char *name = SDL_GetRendererName(renderer);
    return name && !strcmp(name, "opengl") &&
        SDL_GetRenderWindow(renderer) &&
        SDL_GL_GetCurrentWindow() == SDL_GetRenderWindow(renderer) &&
        SDL_GL_GetCurrentContext() && !SDL_GetRenderTarget(renderer) &&
        SDL_GetRenderOutputSize(renderer, &width, &height) &&
        width == layout->width && height == layout->height &&
        SDL_GetRenderLogicalPresentation(renderer, &lw, &lh, &logical) &&
        logical == SDL_LOGICAL_PRESENTATION_DISABLED &&
        SDL_GetRenderScale(renderer, &sx, &sy) && sx == 1.0f && sy == 1.0f &&
        SDL_GetRenderViewport(renderer, &viewport) &&
        viewport.x == 0 && viewport.y == 0 &&
        viewport.w == width && viewport.h == height &&
        !SDL_RenderClipEnabled(renderer);
}

static SDL_Texture *wrap_world(SDL_Renderer *renderer, unsigned int name,
                               int width, int height)
{
    SDL_Texture *texture = NULL;
    SDL_PropertiesID props = SDL_CreateProperties();
    if (!props) return NULL;
    if (SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_FORMAT_NUMBER, SDL_PIXELFORMAT_RGBA32) &&
        SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_ACCESS_NUMBER, SDL_TEXTUREACCESS_STATIC) &&
        SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_WIDTH_NUMBER, width) &&
        SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_HEIGHT_NUMBER, height) &&
        SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_OPENGL_TEXTURE_NUMBER, name))
        texture = SDL_CreateTextureWithProperties(renderer, props);
    SDL_DestroyProperties(props);
    if (texture && (!SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_NONE) ||
                    !SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST))) {
        SDL_DestroyTexture(texture);
        return NULL;
    }
    return texture;
}

static int hud_page_changed(const CSB_V22_WideSDL *state,
                            const CSB_V22_WideHud *layout,
                            const uint8_t indices[320 * 200])
{
    if (!state->hud_valid || state->hud_viewport_y != layout->source[0].height) return 1;
    for (int i=0; i<3; ++i) {
        const CSB_V22_HudRect *s=&layout->source[i];
        for (int y=0; y<s->height; ++y) {
            size_t offset=(size_t)(s->y+y)*320u+(size_t)s->x;
            if (memcmp(state->hud_indices+offset, indices+offset, (size_t)s->width)) return 1;
        }
    }
    return 0;
}

int csb_v22_wide_sdl_compose(CSB_V22_WideSDL *state, SDL_Renderer *renderer,
    unsigned int world_texture, const CSB_V22_WideHud *layout,
    const uint8_t indices[320 * 200], const uint8_t palette[256][3],
    CSB_V22_WideCapture capture, void *context)
{
    return csb_v22_wide_sdl_compose_page(state, renderer, world_texture, layout,
        indices, palette, NULL, capture, context);
}

int csb_v22_wide_sdl_compose_page(CSB_V22_WideSDL *state, SDL_Renderer *renderer,
    unsigned int world_texture, const CSB_V22_WideHud *layout,
    const uint8_t indices[320 * 200], const uint8_t palette[256][3],
    const CSB_V22_HudPage *page, CSB_V22_WideCapture capture, void *context)
{
    const int scale = page ? page->scale : 1;
    CSB_V22_WideHud expected;
    SDL_FRect full;
    if (!state) return 0;
    state->capture = NULL;
    state->context = NULL;
    if (!renderer || !world_texture || !layout || !indices || !palette || !capture ||
        (page && (!page->rgba || scale < 2 || scale > 16)) ||
        !csb_v22_wide_hud_layout(layout->width, layout->height,
                                 layout->source[0].height, &expected) ||
        memcmp(layout, &expected, sizeof(expected)) ||
        !renderer_geometry(renderer, layout)) return 0;
    for (int i=0; i<256; ++i)
        for (int c=0; c<3; ++c) if (palette[i][c] > 63) return 0;
    if (state->renderer && state->renderer != renderer) csb_v22_wide_sdl_reset(state);
    state->renderer = renderer;
    if (state->world && (state->world_name != world_texture ||
        state->layout.width != layout->width || state->layout.height != layout->height)) {
        SDL_DestroyTexture(state->world);
        state->world = NULL;
    }
    if (!state->world) {
        state->world = wrap_world(renderer, world_texture, layout->width, layout->height);
        if (!state->world) return 0;
        state->world_name = world_texture;
    }
    if (state->hud && scale != (state->page.rgba ? state->page.scale : 1)) {
        SDL_DestroyTexture(state->hud);
        state->hud = NULL;
    }
    state->page = page ? *page : (CSB_V22_HudPage){0};
    if (!state->hud) {
        state->hud = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                                       SDL_TEXTUREACCESS_STREAMING,
                                       320 * scale, 200 * scale);
        if (!state->hud || !SDL_SetTextureBlendMode(state->hud, SDL_BLENDMODE_NONE) ||
            !SDL_SetTextureScaleMode(state->hud, SDL_SCALEMODE_NEAREST)) {
            if (state->hud) SDL_DestroyTexture(state->hud);
            state->hud = NULL;
            return 0;
        }
        state->hud_valid = 0;
    }
    /* Ignore the source viewport when comparing pages. It changes with the
     * world and is never sampled by the HUD strips. */
    if (hud_page_changed(state, layout, indices) ||
        memcmp(state->hud_palette, palette, sizeof(state->hud_palette))) {
        state->hud_valid = 0;
        for (int i=0; i<320*200; ++i) {
            for (int c=0; c<3; ++c) {
                uint8_t v = palette[indices[i]][c];
                state->hud_rgba[i*4+c] = (uint8_t)((v << 2) | (v >> 4));
            }
            state->hud_rgba[i*4+3] = 255;
        }
        if (page) {
            /* The viewport part is never sampled. Upload the strips only. */
            const int stride = 320 * scale * 4;
            for (int i=0; i<3; ++i) {
                const CSB_V22_HudRect *s = &layout->source[i];
                const SDL_Rect strip = {s->x*scale, s->y*scale,
                                        s->width*scale, s->height*scale};
                if (!SDL_UpdateTexture(state->hud, &strip, page->rgba +
                        (size_t)strip.y*stride + (size_t)strip.x*4u, stride)) return 0;
            }
        } else if (!SDL_UpdateTexture(state->hud, NULL, state->hud_rgba, 320*4)) return 0;
        memcpy(state->hud_indices, indices, sizeof(state->hud_indices));
        memcpy(state->hud_palette, palette, sizeof(state->hud_palette));
        state->hud_viewport_y = layout->source[0].height;
        state->hud_valid = 1;
    }
    full = (SDL_FRect){0, 0, (float)layout->width, (float)layout->height};
    if (!SDL_RenderTexture(renderer, state->world, NULL, &full)) return 0;
    for (int i=0; i<3; ++i) {
        const CSB_V22_HudRect *s = &layout->source[i], *d = &layout->destination[i];
        /* SDL's nearest sampler normally samples at the destination pixel
         * center. Shift the UVs by half a destination pixel to match the
         * source compositor's floor(pixel * source_size / destination_size).
         * A tiny positive bias protects exact integer boundaries. */
        float u0 = ((float)s->x - (float)s->width/(2.0f*d->width) + 0.0001f)/320.0f;
        float v0 = ((float)s->y - (float)s->height/(2.0f*d->height) + 0.0001f)/200.0f;
        float u1 = u0 + (float)s->width/320.0f;
        float v1 = v0 + (float)s->height/200.0f;
        if (page) {
            /* Pixel centers, with page_coordinate()'s boundary bias. */
            u0 = ((float)(s->x*scale) + 0.25f/d->width)/(320.0f*scale);
            v0 = ((float)(s->y*scale) + 0.25f/d->height)/(200.0f*scale);
            u1 = u0 + (float)s->width/320.0f;
            v1 = v0 + (float)s->height/200.0f;
        }
        const SDL_FColor white = {1,1,1,1};
        SDL_Vertex vertices[4] = {
            {{(float)d->x,(float)d->y},white,{u0,v0}},
            {{(float)(d->x+d->width),(float)d->y},white,{u1,v0}},
            {{(float)(d->x+d->width),(float)(d->y+d->height)},white,{u1,v1}},
            {{(float)d->x,(float)(d->y+d->height)},white,{u0,v1}}
        };
        static const int triangles[6] = {0,1,2,0,2,3};
        if (!SDL_RenderGeometry(renderer, state->hud, vertices, 4, triangles, 6)) return 0;
    }
    state->layout = *layout;
    state->capture = capture;
    state->context = context;
    return 1;
}

int csb_v22_wide_sdl_capture(CSB_V22_WideSDL *state, uint8_t *pixels,
                              size_t size, int stride)
{
    size_t row;
    if (!state || !state->capture || !pixels || stride <= 0 ||
        state->layout.width <= 0 || state->layout.height <= 0) return 0;
    row = (size_t)state->layout.width * 4u;
    if ((size_t)stride < row || size < row ||
        (state->layout.height > 1 &&
         (size - row) / (size_t)(state->layout.height - 1) < (size_t)stride)) return 0;
    if (!state->capture(state->context, pixels, size, stride)) return 0;
    if (state->page.rgba)
        return csb_v22_wide_hud_composite_page(&state->layout, &state->page,
                                               pixels, size, stride);
    return csb_v22_wide_hud_composite(&state->layout, state->hud_rgba,
        sizeof(state->hud_rgba), 320*4, pixels, size, stride);
}
