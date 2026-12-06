#include "render_sdl_m11.h"

#include <SDL3/SDL.h>
#if !SDL_VERSION_ATLEAST(3, 0, 0)
#include <SDL.h>
#endif

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int pixel_rgb(SDL_Renderer *renderer, int x, int y,
                     uint8_t *red, uint8_t *green, uint8_t *blue) {
#if SDL_VERSION_ATLEAST(3, 0, 0)
    SDL_Surface *surface = SDL_RenderReadPixels(renderer, NULL);
    if (!surface) return 0;
    {
        const uint8_t *pixel = (const uint8_t *)surface->pixels +
            (size_t)y * (size_t)surface->pitch +
            (size_t)x * (size_t)SDL_BYTESPERPIXEL(surface->format);
        /* Both fixture colors are achromatic, so channel byte order does
         * not affect the white-versus-black boundary assertions. */
        *red = pixel[0]; *green = pixel[1]; *blue = pixel[2];
    }
    SDL_DestroySurface(surface);
    return 1;
#else
    uint8_t rgba[4];
    if (SDL_RenderReadPixels(renderer, &(SDL_Rect){x, y, 1, 1},
                             SDL_PIXELFORMAT_RGBA32, rgba, sizeof(rgba)) != 0)
        return 0;
    *red = rgba[0]; *green = rgba[1]; *blue = rgba[2];
    return 1;
#endif
}

int main(void) {
    static unsigned char frame[M11_FB_BYTES];
    uint8_t palette[256][3] = {{0}};
    uint8_t edgeR, edgeG, edgeB, innerR, innerG, innerB;
    SDL_Renderer *renderer;
    int ok = 0;

    memset(frame, 1, sizeof(frame));
    palette[1][0] = palette[1][1] = palette[1][2] = 255;
    if (M11_Render_Init(1280, 800, M11_SCALE_STRETCH) != M11_RENDER_OK)
        return 77;
    renderer = M11_Render_GetRenderer();
    if (!renderer ||
        M11_Render_SetIndexedPaletteRgb8(palette) != M11_RENDER_OK ||
        M11_Render_SetScaleFilter(M11_SCALE_FILTER_NEAREST) != M11_RENDER_OK ||
        M11_Render_SetPixelGrid(1, 100) != M11_RENDER_OK)
        goto done;

    M11_Render_SetV2PresentationActive(0);
    if (M11_Render_PresentIndexed(frame, M11_FB_WIDTH, M11_FB_HEIGHT) !=
            M11_RENDER_OK ||
        !pixel_rgb(renderer, 4, 5, &edgeR, &edgeG, &edgeB) ||
        !pixel_rgb(renderer, 5, 5, &innerR, &innerG, &innerB) ||
        edgeR != 255 || edgeG != 255 || edgeB != 255 ||
        innerR != 255 || innerG != 255 || innerB != 255) {
        fprintf(stderr, "V1 presentation was altered by the V2 pixel grid\n");
        goto done;
    }

    M11_Render_SetV2PresentationActive(1);
    if (M11_Render_PresentIndexed(frame, M11_FB_WIDTH, M11_FB_HEIGHT) !=
            M11_RENDER_OK ||
        !pixel_rgb(renderer, 4, 5, &edgeR, &edgeG, &edgeB) ||
        !pixel_rgb(renderer, 5, 5, &innerR, &innerG, &innerB) ||
        !(edgeR < 255 && edgeG < 255 && edgeB < 255) ||
        innerR != 255 || innerG != 255 || innerB != 255) {
        fprintf(stderr, "V2 pixel grid did not darken only the scaled-pixel edge\n");
        goto done;
    }
    puts("PASS: pixel grid is absent in V1 and active only in V2 presentation");
    ok = 1;
done:
    M11_Render_Shutdown();
    return ok ? 0 : 1;
}
