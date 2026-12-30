#include "../src/engine/m11_render_rgba_tiles.h"
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void)
{
    enum { W = 11, H = 7, SW = 17, SH = 13 };
    unsigned char pixels[W * H * 4];
    SDL_Surface *a = SDL_CreateSurface(SW, SH, SDL_PIXELFORMAT_RGBA32);
    SDL_Surface *b = SDL_CreateSurface(SW, SH, SDL_PIXELFORMAT_RGBA32);
    assert(a && b);
    SDL_Renderer *ra = SDL_CreateSoftwareRenderer(a);
    SDL_Renderer *rb = SDL_CreateSoftwareRenderer(b);
    assert(ra && rb);
    for (int i = 0; i < W * H; ++i) {
        pixels[i*4] = (unsigned char)(i*13);
        pixels[i*4+1] = (unsigned char)(i*31);
        pixels[i*4+2] = (unsigned char)(i*7);
        pixels[i*4+3] = 255;
    }
    SDL_Texture *t = SDL_CreateTexture(ra, SDL_PIXELFORMAT_RGBA32,
                                      SDL_TEXTUREACCESS_STREAMING, W, H);
    assert(t && SDL_UpdateTexture(t, NULL, pixels, W*4));
    const int sizes[][2]={{W,H},{8,9},{13,5},{7,11},{12,8}};
    for (int linear=0;linear<2;++linear) {
      assert(SDL_SetTextureScaleMode(t, linear ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST));
      for (unsigned k=0;k<sizeof(sizes)/sizeof(sizes[0]);++k) {
        int ow=sizes[k][0], oh=sizes[k][1];
        assert(SDL_SetRenderDrawColor(ra, 9, 8, 7, 255));
        assert(SDL_SetRenderDrawColor(rb, 9, 8, 7, 255));
        assert(SDL_RenderClear(ra) && SDL_RenderClear(rb));
        SDL_FRect dst = {3, 2, ow, oh};
        assert(SDL_RenderTexture(ra, t, NULL, &dst));
        assert(linear ? m11_render_rgba_tiles_linear(rb,pixels,W,H,3,2,ow,oh,3) :
                        m11_render_rgba_tiles(rb,pixels,W,H,3,2,ow,oh,3));
        assert(SDL_RenderPresent(ra) && SDL_RenderPresent(rb));
        for (int y=0; y<SH; ++y)
          assert(memcmp((unsigned char *)a->pixels + y*a->pitch,
                        (unsigned char *)b->pixels + y*b->pitch, SW*4) == 0);
      }
    }
    SDL_DestroyTexture(t);
    SDL_DestroyRenderer(ra); SDL_DestroyRenderer(rb);
    SDL_DestroySurface(a); SDL_DestroySurface(b);
    puts("tiled pixels match");
    return 0;
}
