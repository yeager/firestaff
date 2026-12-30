/* Exercise the actual M11 SDL compositor without linking the whole game.
 * Intercept present only to capture the backbuffer before it is swapped.
 * This focused Linux/GL test uses a synthetic texture. The separate F31
 * probe checks the real source viewport and shared producer session. */
#define GL_GLEXT_PROTOTYPES 1
#include <GL/gl.h>
#include <GL/glext.h>
#include <SDL3/SDL.h>
static bool test_present(SDL_Renderer *renderer);
static bool test_set_target(SDL_Renderer *renderer, SDL_Texture *texture);
#define SDL_RenderPresent test_present
#define SDL_SetRenderTarget test_set_target
#include "../src/engine/render_sdl_m11.c"
/* The present path marks DM1 frame steps. This test links no DM1 scene. */
int dm1_modern_stage_enabled;
void dm1_modern_stage_add(const char *name) { (void)name; }
#undef SDL_RenderPresent
#undef SDL_SetRenderTarget

static SDL_Surface *observed;
static int captures;
static int fail_window_target;
static unsigned char expected[640 * 400 * 4];

static bool test_set_target(SDL_Renderer *renderer, SDL_Texture *texture)
{
    if (!texture && fail_window_target > 0) {
        --fail_window_target;
        return false;
    }
    return SDL_SetRenderTarget(renderer, texture);
}

static bool test_present(SDL_Renderer *renderer)
{
    SDL_Surface *raw;
    if (observed) SDL_DestroySurface(observed);
    raw = SDL_RenderReadPixels(renderer, NULL);
    observed = raw ? SDL_ConvertSurface(raw, SDL_PIXELFORMAT_RGBA32) : NULL;
    if (raw) SDL_DestroySurface(raw);
    return SDL_RenderPresent(renderer);
}

static int capture(void *context, unsigned char *pixels, size_t size, int stride)
{
    (void)context;
    if (size != sizeof(expected) || stride != 640 * 4) return 0;
    memcpy(pixels, expected, size);
    ++captures;
    return 1;
}

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "shared M11 test failed at %d: %s (%s)\n", \
            __LINE__, #expr, SDL_GetError()); return 1; } } while (0)

int main(void)
{
    SDL_Window *window;
    SDL_Renderer *renderer;
    GLuint texture;
    unsigned char *view = malloc(448u * 272u * 4u);
    unsigned char indices[320 * 200], palette[256][3];
    int dx, dy, dw, dh, width, height, differences = 0;
    const unsigned char *pixels;
    if (!SDL_Init(SDL_INIT_VIDEO)) return 77;
    window = SDL_CreateWindow("CSB shared M11 test", 640, 480, SDL_WINDOW_HIDDEN);
    renderer = window ? SDL_CreateRenderer(window, "opengl") : NULL;
    if (!renderer) return 77;
    CHECK(view && SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255));
    g_state.initialised = 1;
    g_state.window = window;
    g_state.renderer = renderer;
    g_state.windowW = g_state.renderW = 640;
    g_state.windowH = g_state.renderH = 480;
    g_state.globalBrightness = 100;
    g_state.scaleFilter = M11_SCALE_FILTER_NEAREST;
    CHECK(!M11_Render_HasSharedGLPresentation());
    g_state.globalBrightness = 99;
    CHECK(!M11_Render_BeginSharedGL());
    g_state.globalBrightness = 100;
    g_state.scaleFilter = M11_SCALE_FILTER_LINEAR;
    CHECK(!M11_Render_BeginSharedGL());
    g_state.scaleFilter = M11_SCALE_FILTER_NEAREST;
    CHECK(M11_Render_BeginSharedGL());
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    for (int y = 0; y < 272; ++y) for (int x = 0; x < 448; ++x) {
        size_t i = ((size_t)y * 448 + x) * 4u;
        view[i] = x % 251; view[i+1] = y % 251;
        view[i+2] = 123; view[i+3] = 255;
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 448, 272, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, view);
    for (int i = 0; i < 320 * 200; ++i) indices[i] = i % 16;
    for (int i = 0; i < 256; ++i)
        for (int c = 0; c < 3; ++c) palette[i][c] = (i+c) % 64;
    for (int y = 0; y < 400; ++y) for (int x = 0; x < 640; ++x) {
        unsigned char *out = expected + ((size_t)y * 640 + x) * 4u;
        if (x < 448 && y >= 66 && y < 338)
            memcpy(out, view + (((size_t)(y-66) * 448 + x) * 4u), 4);
        else {
            int color = indices[(y/2) * 320 + x/2];
            for (int c = 0; c < 3; ++c) {
                unsigned char v = palette[color][c];
                out[c] = (unsigned char)((v << 2) | (v >> 4));
            }
            out[3] = 255;
        }
    }
    CHECK(M11_Render_PresentSharedGL(texture, 448, 272, 2, 0, 33,
                                     indices, palette, capture, NULL));
    CHECK(observed && observed->w == 640 && observed->h == 480);
    m11_compute_present_rect(&dx, &dy, &dw, &dh);
    CHECK(dx == 0 && dy == 40 && dw == 640 && dh == 400);
    for (int y = 0; y < observed->h; ++y) for (int x = 0; x < observed->w; ++x) {
        unsigned char black[4] = {0,0,0,255};
        const unsigned char *want = y >= dy && y < dy + dh
            ? expected + ((size_t)(y-dy) * 640 + x) * 4u : black;
        const unsigned char *got = (const unsigned char *)observed->pixels +
            (size_t)y * observed->pitch + x * 4u;
        differences += memcmp(want, got, 4) != 0;
    }
    CHECK(!differences && !captures && M11_Render_HasSharedGLPresentation());
    pixels = M11_Render_GetPresentedRGBA(&width, &height);
    CHECK(pixels && width == 640 && height == 400 && captures == 1 &&
          !memcmp(pixels, expected, sizeof(expected)));
    CHECK(M11_Render_GetPresentedRGBA(NULL, NULL) && captures == 1);
    /* A pending capture is resolved while the producer still exists. */
    CHECK(M11_Render_BeginSharedGL() &&
          M11_Render_PresentSharedGL(texture, 448, 272, 2, 0, 33,
                                     indices, palette, capture, NULL));
    M11_Render_ReleaseSharedGL();
    CHECK(captures == 2 && M11_Render_GetPresentedRGBA(&width, &height));
    CHECK(M11_Render_PresentSharedGL(texture, 448, 272, 2, 0, 33,
                                     indices, palette, capture, NULL));
    CHECK(M11_Render_PresentRGBA(expected, 640, 400) == M11_RENDER_OK);
    pixels = M11_Render_GetPresentedRGBA(&width, &height);
    CHECK(pixels && !memcmp(pixels, expected, sizeof(expected)) && captures == 2 &&
          !M11_Render_HasSharedGLPresentation());
    /* A transient restore failure is retried. A persistent failure must
     * not present the CPU fallback into the offscreen target. */
    CHECK(M11_Render_BeginSharedGL());
    fail_window_target = 1;
    CHECK(M11_Render_PresentSharedGL(texture, 448, 272, 2, 0, 33,
                                     indices, palette, capture, NULL));
    CHECK(!SDL_GetRenderTarget(renderer) && !fail_window_target);
    CHECK(M11_Render_BeginSharedGL());
    fail_window_target = 3;
    CHECK(!M11_Render_PresentSharedGL(texture, 448, 272, 2, 0, 33,
                                      indices, palette, capture, NULL));
    CHECK(SDL_GetRenderTarget(renderer) == g_state.shared_page);
    CHECK(M11_Render_PresentRGBA(expected, 640, 400) == M11_RENDER_ERR_RENDERER);
    CHECK(!fail_window_target);
    CHECK(M11_Render_PresentRGBA(expected, 640, 400) == M11_RENDER_OK &&
          !SDL_GetRenderTarget(renderer));
    M11_Render_ReleaseSharedGL();
    glDeleteTextures(1, &texture);
    if (g_state.texture) SDL_DestroyTexture(g_state.texture);
    free(g_state.presentBuffer);
    SDL_DestroyRenderer(renderer);
    renderer = SDL_CreateRenderer(window, "software");
    CHECK(renderer);
    g_state.renderer = renderer;
    CHECK(!M11_Render_BeginSharedGL());
    if (observed) SDL_DestroySurface(observed);
    free(view);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    printf("M11 shared composition, capture, CPU fallback and backend guard passed\n");
    return 0;
}
