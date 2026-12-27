#include "screenshot_m11.h"
#include "render_sdl_m11.h"

#include <SDL3/SDL.h>
#include <stdlib.h>
#include <string.h>

int M11_Screenshot_CaptureRendererRGBA(const char* outputDir,
                                       char* outPath, int outPathCap)
{
    SDL_Renderer *renderer = M11_Render_GetRenderer();
    SDL_Surface *surface, *converted;
    unsigned char *pixels;
    int captured = 0;
    if (!renderer) return 0;
    surface = SDL_RenderReadPixels(renderer, NULL);
    if (!surface) return 0;
    converted = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(surface);
    if (!converted || converted->w <= 0 || converted->h <= 0 ||
        converted->w > 4096 || converted->h > 4096 ||
        converted->pitch < converted->w * 4) {
        if (converted) SDL_DestroySurface(converted);
        return 0;
    }
    pixels = malloc((size_t)converted->w * (size_t)converted->h * 4u);
    if (pixels) {
        for (int y = 0; y < converted->h; ++y)
            memcpy(pixels + (size_t)y * (size_t)converted->w * 4u,
                   (const unsigned char *)converted->pixels +
                       (size_t)y * (size_t)converted->pitch,
                   (size_t)converted->w * 4u);
        captured = M11_Screenshot_CaptureRGBA(pixels, converted->w,
            converted->h, outputDir, outPath, outPathCap);
        free(pixels);
    }
    SDL_DestroySurface(converted);
    return captured;
}
