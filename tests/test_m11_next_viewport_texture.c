#include "render_sdl_m11.h"

#include <SDL3/SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int pixel_is(SDL_Renderer *renderer, int x, int y,
                    uint8_t red, uint8_t green, uint8_t blue)
{
    SDL_Surface *surface = SDL_RenderReadPixels(renderer, NULL);
    uint8_t r = 0u, g = 0u, b = 0u, a = 0u;
    int ok = surface && SDL_ReadSurfacePixel(surface, x, y, &r, &g, &b, &a) &&
        r == red && g == green && b == blue && a == 255u;
    if (surface) SDL_DestroySurface(surface);
    return ok;
}

int main(void)
{
    uint8_t framebuffer[M11_FB_BYTES];
    uint8_t palette[256][3] = {{0}};
    uint8_t pixels[224u * 136u * 4u];
    SDL_Renderer *renderer;
    SDL_Texture *texture = NULL;
    int result = 1;
    memset(framebuffer, 1, sizeof(framebuffer));
    palette[1][0] = palette[1][1] = palette[1][2] = 255u;
    for (size_t i = 0u; i < sizeof(pixels); i += 4u) {
        pixels[i] = 200u;
        pixels[i + 1u] = 20u;
        pixels[i + 2u] = 30u;
        pixels[i + 3u] = 255u;
    }
    if (M11_Render_InitWithWindowMode(320, 200, M11_SCALE_STRETCH,
            M11_WINDOW_MODE_WINDOWED) != M11_RENDER_OK)
        return 77;
    renderer = M11_Render_GetRenderer();
    if (!renderer || M11_Render_SetIndexedPaletteRgb8(palette) !=
            M11_RENDER_OK ||
        M11_Render_SetScaleFilter(M11_SCALE_FILTER_NEAREST) != M11_RENDER_OK)
        goto done;
    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                                SDL_TEXTUREACCESS_STATIC, 224, 136);
    if (!texture || !SDL_UpdateTexture(texture, NULL, pixels, 224 * 4))
        goto done;
    if (M11_Render_SetNextViewportTexture(texture, 0, 40, 225, 136) !=
            M11_RENDER_ERR_INVALID_ARG ||
        M11_Render_SetNextViewportTexture(texture, 0, 40, 224, 136) !=
            M11_RENDER_OK ||
        M11_Render_PresentIndexed(framebuffer, 320, 200) != M11_RENDER_OK ||
        !pixel_is(renderer, 0, 39, 255, 255, 255) ||
        !pixel_is(renderer, 0, 40, 200, 20, 30) ||
        !pixel_is(renderer, 223, 175, 200, 20, 30) ||
        !pixel_is(renderer, 224, 175, 255, 255, 255) ||
        !pixel_is(renderer, 0, 176, 255, 255, 255) ||
        framebuffer[40u * 320u] != 1u)
        goto done;
    if (M11_Render_PresentIndexed(framebuffer, 320, 200) != M11_RENDER_OK ||
        !pixel_is(renderer, 0, 40, 255, 255, 255))
        goto done;
    if (M11_Render_SetNextViewportTexture(texture, 0, 40, 224, 136) !=
            M11_RENDER_OK ||
        M11_Render_PresentIndexedToResolution(framebuffer, 320, 200,
                                              640, 400) != M11_RENDER_OK ||
        !pixel_is(renderer, 0, 40, 200, 20, 30) ||
        !pixel_is(renderer, 224, 40, 255, 255, 255))
        goto done;
    puts("PASS: one-shot viewport texture respects DM2 RECT_7 and source HUD");
    result = 0;
done:
    M11_Render_ClearNextViewportTexture();
    if (texture) SDL_DestroyTexture(texture);
    M11_Render_Shutdown();
    return result;
}
