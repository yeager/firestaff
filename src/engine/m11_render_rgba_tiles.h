#ifndef M11_RENDER_RGBA_TILES_H
#define M11_RENDER_RGBA_TILES_H
#include <SDL3/SDL.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
/* Render into the same integer destination rectangle as the normal nearest
 * texture path. Tiles are already at output size and never filtered across
 * seams. SDL software nearest uses a 16.16 source step with a half-step start. */
static bool m11_render_rgba_tiles(SDL_Renderer *renderer, const unsigned char *pixels,
                                  int width, int height, int x, int y,
                                  int out_w, int out_h, int limit)
{
    SDL_Texture *texture = NULL;
    unsigned char *scratch = NULL;
    int tile_w, tile_h;
    if (!renderer || !pixels || width <= 0 || height <= 0 ||
        out_w <= 0 || out_h <= 0 || width > INT_MAX / 4 ||
        limit <= 0 || limit > 4096) return false;
    tile_w = out_w < limit ? out_w : limit;
    tile_h = out_h < limit ? out_h : limit;
    while (tile_w > 0 && tile_h > 0) {
        texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                                    SDL_TEXTUREACCESS_STREAMING, tile_w, tile_h);
        if (texture) break;
        if (tile_w == 1 && tile_h == 1) return false;
        if (tile_w > 1) tile_w = (tile_w + 1) / 2;
        if (tile_h > 1) tile_h = (tile_h + 1) / 2;
    }
    if (!texture) return false;
    scratch = malloc((size_t)tile_w * tile_h * 4u);
    if (!scratch) { SDL_DestroyTexture(texture); return false; }
    uint64_t dx = ((uint64_t)width << 16) / (unsigned)out_w;
    uint64_t dy = ((uint64_t)height << 16) / (unsigned)out_h;
    for (int ty = 0; ty < out_h; ty += tile_h) {
        int h = out_h - ty < tile_h ? out_h - ty : tile_h;
        for (int tx = 0; tx < out_w; tx += tile_w) {
            int w = out_w - tx < tile_w ? out_w - tx : tile_w;
            for (int j = 0; j < h; ++j) {
                size_t sy = (size_t)((dy / 2u + (uint64_t)(ty+j)*dy) >> 16);
                if (sy >= (size_t)height) sy = (size_t)height-1u;
                for (int i = 0; i < w; ++i) {
                    size_t sx = (size_t)((dx / 2u + (uint64_t)(tx+i)*dx) >> 16);
                    if (sx >= (size_t)width) sx = (size_t)width-1u;
                    memcpy(scratch + ((size_t)j*tile_w+i)*4u,
                           pixels + (sy*(size_t)width+sx)*4u, 4u);
                }
            }
            SDL_Rect update = {0, 0, w, h};
            SDL_FRect src = {0, 0, (float)w, (float)h};
            SDL_FRect dst = {(float)(x + tx), (float)(y + ty), (float)w, (float)h};
            if (!SDL_UpdateTexture(texture, &update, scratch, tile_w * 4) ||
                !SDL_RenderTexture(renderer, texture, &src, &dst)) {
                free(scratch); SDL_DestroyTexture(texture); return false;
            }
        }
    }
    free(scratch);
    SDL_DestroyTexture(texture);
    return true;
}
/* SDL's software surface scaler uses the same linear sampling as the
 * software renderer. Scale once before splitting, so neighboring tiles
 * share the interpolation samples at their edges. Hardware renderers can
 * differ in interpolation precision. */
static bool m11_render_rgba_tiles_linear(SDL_Renderer *renderer,
    const unsigned char *pixels, int width, int height, int x, int y,
    int out_w, int out_h, int limit)
{
    if (!pixels || width<=0 || height<=0 || width>INT_MAX/4 ||
        out_w<=0 || out_w>INT_MAX/4 || out_h<=0) return false;
    if (width==out_w && height==out_h)
        return m11_render_rgba_tiles(renderer,pixels,width,height,x,y,out_w,out_h,limit);
    SDL_Surface *src=SDL_CreateSurfaceFrom(width,height,SDL_PIXELFORMAT_RGBA32,
                                           (void *)pixels,width*4);
    if (!src) return false;
    SDL_Surface *scaled=SDL_ScaleSurface(src,out_w,out_h,SDL_SCALEMODE_LINEAR);
    SDL_DestroySurface(src);
    if (!scaled) return false;
    bool ok=scaled->format==SDL_PIXELFORMAT_RGBA32 && scaled->pitch==out_w*4 &&
        m11_render_rgba_tiles(renderer,scaled->pixels,out_w,out_h,x,y,out_w,out_h,limit);
    SDL_DestroySurface(scaled);
    return ok;
}
#endif
