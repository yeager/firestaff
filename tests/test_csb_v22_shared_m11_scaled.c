/* Compare the shared SDL page with the CPU bridge at fractional display
 * scales. Asymmetric, high-frequency patterns expose sampling and flips. */
#define GL_GLEXT_PROTOTYPES 1
#include <GL/gl.h>
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool test_present(SDL_Renderer *renderer);
#define SDL_RenderPresent test_present
#include "../src/engine/render_sdl_m11.c"
/* The present path marks DM1 frame steps. This test links no DM1 scene. */
int dm1_modern_stage_enabled;
void dm1_modern_stage_add(const char *name) { (void)name; }
#undef SDL_RenderPresent

static SDL_Surface *observed;

static bool test_present(SDL_Renderer *renderer)
{
    SDL_Surface *raw = SDL_RenderReadPixels(renderer, NULL);
    SDL_Surface *rgba = raw ? SDL_ConvertSurface(raw, SDL_PIXELFORMAT_RGBA32) : NULL;
    if (raw) SDL_DestroySurface(raw);
    if (observed) SDL_DestroySurface(observed);
    observed = rgba;
    return SDL_RenderPresent(renderer);
}

/* No capture is requested in this presentation comparison. */
static int capture(void *context, unsigned char *pixels, size_t size, int stride)
{
    (void)context; (void)pixels; (void)size; (void)stride;
    return 0;
}

int main(int argc, char **argv)
{
    int ox, oy, dw, dh, scale, w, h, fw, fh;
    int dx, dy, rw, rh;
    unsigned char *view, *page;
    unsigned char indices[320 * 200], palette[256][3];
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *overlay = NULL;
    SDL_Surface *shared;
    GLuint texture;
    size_t differences = 0;
    if (argc != 6 && argc != 7) return 2;
    dw = atoi(argv[1]); dh = atoi(argv[2]); scale = atoi(argv[3]);
    ox = atoi(argv[4]); oy = atoi(argv[5]);
    if (scale < 1 || scale > 12 || ox < 0 || ox > 96 || oy < 0 || oy > 64)
        return 2;
    w = 224 * scale; h = 136 * scale;
    fw = 320 * scale; fh = 200 * scale;
    view = malloc((size_t)w * h * 4);
    page = malloc((size_t)fw * fh * 4);
    if (!view || !page) return 1;
    if (!SDL_Init(SDL_INIT_VIDEO)) return 77;
    window = SDL_CreateWindow("CSB fractional composition", dw, dh, SDL_WINDOW_HIDDEN);
    renderer = window ? SDL_CreateRenderer(window, "opengl") : NULL;
    if (!renderer) return 77;
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    g_state.initialised = 1;
    g_state.window = window; g_state.renderer = renderer;
    g_state.windowW = g_state.renderW = dw;
    g_state.windowH = g_state.renderH = dh;
    g_state.globalBrightness = 100;
    g_state.scaleFilter = M11_SCALE_FILTER_NEAREST;
    g_state.scaleMode = M11_SCALE_FIT;
    g_state.displayAspectMode = M11_DISPLAY_ASPECT_CONTENT;
    if (!M11_Render_BeginSharedGL()) return 1;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
        size_t i = ((size_t)y * w + x) * 4;
        view[i] = x % 251; view[i+1] = y % 251;
        view[i+2] = (x+y) % 251; view[i+3] = 255;
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, view);
    for (int i = 0; i < 320 * 200; ++i) indices[i] = (i / 320 + i % 320) % 16;
    for (int i = 0; i < 256; ++i) for (int c = 0; c < 3; ++c)
        palette[i][c] = (i * 3 + c) % 64;
    if (argc == 7) {
        const unsigned char color[4] = {23, 231, 74, 255};
        overlay = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                                    SDL_TEXTUREACCESS_STATIC, 1, 1);
        if (!overlay || !SDL_UpdateTexture(overlay, NULL, color, 4) ||
            !SDL_SetTextureBlendMode(overlay, SDL_BLENDMODE_NONE)) return 1;
        g_state.v2_presentation_active = 1;
        g_state.v2_pixel_grid_enabled = 1;
        g_state.v2_pixel_grid_intensity = 30;
        g_state.nextViewportTexture = overlay;
        g_state.nextViewportRect = (SDL_Rect){5, 6, 12, 9};
    }
    g_state.contentW = fw; g_state.contentH = fh;
    m11_compute_present_rect(&dx, &dy, &rw, &rh);
    if (!M11_Render_PresentSharedGL(texture, w, h, scale, ox, oy,
                                   indices, palette, capture, NULL) || !observed)
        return 1;
    shared = observed;
    observed = NULL;
    for (int y = 0; y < fh; ++y) for (int x = 0; x < fw; ++x) {
        unsigned char *out = page + ((size_t)y * fw + x) * 4;
        if (x >= ox * scale && x < ox * scale + w &&
            y >= oy * scale && y < oy * scale + h) {
            memcpy(out, view + ((size_t)(y-oy*scale)*w+x-ox*scale)*4, 4);
        } else {
            int color = indices[(y / scale) * 320 + x / scale];
            for (int c = 0; c < 3; ++c) {
                unsigned char v = palette[color][c];
                out[c] = (v << 2) | (v >> 4);
            }
            out[3] = 255;
        }
    }
    if (overlay) {
        g_state.nextViewportTexture = overlay;
        g_state.nextViewportRect = (SDL_Rect){5, 6, 12, 9};
    }
    if (M11_Render_PresentRGBA(page, fw, fh) != M11_RENDER_OK || !observed ||
        shared->w != observed->w || shared->h != observed->h) return 1;
    for (int y = 0; y < observed->h; ++y) for (int x = 0; x < observed->w; ++x) {
        const unsigned char *a = (unsigned char *)shared->pixels + y*shared->pitch+x*4;
        const unsigned char *b = (unsigned char *)observed->pixels + y*observed->pitch+x*4;
        differences += memcmp(a, b, 4) != 0;
    }
    printf("%dx%d page=%dx%d rect=%d,%d %dx%d source=%d,%d differences=%zu\n",
           dw, dh, fw, fh, dx, dy, rw, rh, ox, oy, differences);
    M11_Render_ReleaseSharedGL();
    glDeleteTextures(1, &texture);
    if (overlay) SDL_DestroyTexture(overlay);
    if (g_state.texture) SDL_DestroyTexture(g_state.texture);
    free(g_state.presentBuffer); free(view); free(page);
    SDL_DestroySurface(shared); SDL_DestroySurface(observed);
    SDL_DestroyRenderer(renderer); SDL_DestroyWindow(window); SDL_Quit();
    return differences ? 1 : 0;
}
