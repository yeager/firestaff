#include "csb_v22_wide_sdl.h"
#include <SDL3/SDL_opengl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct World {
    uint8_t *pixels;
    int width, height, calls;
} World;

static int capture(void *context, uint8_t *pixels, size_t size, int stride)
{
    World *w = context;
    if (stride < w->width * 4 || size < (size_t)stride * w->height) return 0;
    ++w->calls;
    for (int y=0; y<w->height; ++y)
        memcpy(pixels + (size_t)y*stride, w->pixels + (size_t)y*w->width*4,
               (size_t)w->width*4);
    return 1;
}

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s (%s)\n", \
    __LINE__, #x, SDL_GetError()); goto fail; } } while (0)

int main(int argc, char **argv)
{
    const int width=argc>1 && !strcmp(argv[1],"--4k") ? 3840 :
                    argc>1 && !strcmp(argv[1],"--wide") ? 1920 : 803;
    const int height=width==3840 ? 2160 : width==1920 ? 540 : 401;
    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    SDL_Surface *surface = NULL, *converted = NULL;
    CSB_V22_WideSDL *state = calloc(1, sizeof(*state));
    CSB_V22_WideHud hud;
    uint8_t indices[320*200], palette[256][3] = {{0}};
    uint8_t hud_rgba[320*200*4], *expected = NULL, *captured = NULL, *big = NULL;
    World world = {NULL, width, height, 0};
    GLuint texture = 0;
    size_t bytes = (size_t)width*height*4;
    int result=1, mismatches=0, hud_diff=0, world_diff=0;
    if (!SDL_Init(SDL_INIT_VIDEO)) return 77;
    window = SDL_CreateWindow("CSB wide composition test", width, height,
                              SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window || !(renderer=SDL_CreateRenderer(window, "opengl"))) {
        result=77; goto fail;
    }
    CHECK(state && csb_v22_wide_hud_layout(width,height,31,&hud));
    CHECK(SDL_RenderClear(renderer) && SDL_FlushRenderer(renderer));
    CHECK(SDL_GL_GetCurrentContext());
    world.pixels = malloc(bytes); expected = malloc(bytes); captured = malloc(bytes);
    CHECK(world.pixels && expected && captured);
    for (int y=0; y<height; ++y) for (int x=0; x<width; ++x) {
        uint8_t *p=world.pixels+((size_t)y*width+x)*4;
        p[0]=(uint8_t)(x%251); p[1]=(uint8_t)(y%251); p[2]=32; p[3]=255;
    }
    for (int i=0; i<256; ++i) {
        palette[i][0]=(uint8_t)(i%64);
        palette[i][1]=(uint8_t)((i*3)%64);
        palette[i][2]=(uint8_t)((i*7)%64);
    }
    for (int i=0; i<320*200; ++i) {
        indices[i]=(uint8_t)((i%320)*3 + (i/320)*5);
        for (int c=0; c<3; ++c) {
            uint8_t v=palette[indices[i]][c];
            hud_rgba[i*4+c]=(uint8_t)((v<<2)|(v>>4));
        }
        hud_rgba[i*4+3]=255;
    }
    glGenTextures(1,&texture);
    glBindTexture(GL_TEXTURE_2D,texture);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,world.pixels);
    CHECK(glGetError()==GL_NO_ERROR);
    CHECK(csb_v22_wide_sdl_compose(state,renderer,texture,&hud,indices,palette,capture,&world));
    CHECK(world.calls==0);
    surface=SDL_RenderReadPixels(renderer,NULL);
    CHECK(surface);
    converted=SDL_ConvertSurface(surface,SDL_PIXELFORMAT_RGBA32);
    CHECK(converted && converted->w==width && converted->h==height);
    memcpy(expected,world.pixels,bytes);
    CHECK(csb_v22_wide_hud_composite(&hud,hud_rgba,sizeof(hud_rgba),320*4,
                                      expected,bytes,width*4));
    for (int y=0; y<height; ++y) for (int x=0; x<width; ++x)
        if (memcmp((uint8_t *)converted->pixels+(size_t)y*converted->pitch+x*4,
                   expected+((size_t)y*width+x)*4,4)) {
            int sx, sy;
            ++mismatches;
            if (csb_v22_wide_hud_hit(&hud,x,y,&sx,&sy)) ++hud_diff;
            else ++world_diff;
            if (mismatches < 4) {
                uint8_t *a=(uint8_t *)converted->pixels+(size_t)y*converted->pitch+x*4;
                uint8_t *b=expected+((size_t)y*width+x)*4;
                fprintf(stderr,"%d,%d actual %u,%u,%u,%u expected %u,%u,%u,%u\n",
                  x,y,a[0],a[1],a[2],a[3],b[0],b[1],b[2],b[3]);
            }
        }
    fprintf(stderr,"SDL composed mismatches vs source nearest: %d / %d\n",
            mismatches,width*height);
    fprintf(stderr,"HUD %d world %d\n",hud_diff,world_diff);
    CHECK(csb_v22_wide_sdl_capture(state,captured,bytes,width*4));
    CHECK(world.calls==1 && !memcmp(captured,expected,bytes));
    CHECK(!csb_v22_wide_sdl_capture(state,captured,bytes-1,width*4) && world.calls==1);
    CHECK(state->hud_valid &&
          csb_v22_wide_sdl_compose(state,renderer,texture,&hud,indices,palette,capture,&world));
    {
        int viewport_pixel=32*320+10;
        uint8_t previous=indices[viewport_pixel];
        indices[viewport_pixel]^=1;
        CHECK(csb_v22_wide_sdl_compose(state,renderer,texture,&hud,indices,palette,capture,&world));
        CHECK(state->hud_indices[viewport_pixel]==previous);
    }
    {
        CSB_V22_WideHud alternate;
        CHECK(csb_v22_wide_hud_layout(width,height,33,&alternate));
        CHECK(csb_v22_wide_sdl_compose(state,renderer,texture,&alternate,indices,palette,capture,&world));
        CHECK(state->hud_viewport_y==33);
        CHECK(csb_v22_wide_sdl_compose(state,renderer,texture,&hud,indices,palette,capture,&world));
        CHECK(state->hud_viewport_y==31);
    }
    const size_t hud_at=(size_t)hud.destination[0].x*4u;
    /* A changed index and then a palette-only change must both invalidate
     * the cached page, including its deferred capture. */
    indices[0]=1;
    CHECK(csb_v22_wide_sdl_compose(state,renderer,texture,&hud,indices,palette,capture,&world));
    CHECK(csb_v22_wide_sdl_capture(state,captured,bytes,width*4));
    CHECK(captured[hud_at]==(uint8_t)((palette[1][0]<<2)|(palette[1][0]>>4)));
    palette[1][0]=42;
    CHECK(csb_v22_wide_sdl_compose(state,renderer,texture,&hud,indices,palette,capture,&world));
    CHECK(csb_v22_wide_sdl_capture(state,captured,bytes,width*4) && captured[hud_at]==170);
    SDL_DestroySurface(converted);
    SDL_DestroySurface(surface);
    converted=NULL;
    surface=SDL_RenderReadPixels(renderer,NULL);
    CHECK(surface && (converted=SDL_ConvertSurface(surface,SDL_PIXELFORMAT_RGBA32)) &&
          ((uint8_t *)converted->pixels)[hud_at]==170);
    {
        /* An enlarged page: GPU output, capture and the CPU compositor
         * show the same pixels, and the source page can return. */
        CSB_V22_HudPage page={NULL,csb_v22_wide_hud_page_scale(height)};
        const int pw=320*page.scale, ph=200*page.scale;
        int differs=0;
        CHECK(page.scale==(height==2160 ? 11 : 3));
        big=malloc((size_t)pw*ph*4u);
        CHECK(big);
        for (int y=0;y<ph;++y) for (int x=0;x<pw;++x) {
            uint8_t *p=big+((size_t)y*pw+x)*4u;
            p[0]=(uint8_t)x; p[1]=(uint8_t)y; p[2]=(uint8_t)((x>>8)*16+(y>>8)); p[3]=255;
        }
        page.rgba=big;
        CHECK(csb_v22_wide_sdl_compose_page(state,renderer,texture,&hud,indices,palette,
                                            &page,capture,&world));
        SDL_DestroySurface(converted); converted=NULL;
        SDL_DestroySurface(surface);
        surface=SDL_RenderReadPixels(renderer,NULL);
        CHECK(surface && (converted=SDL_ConvertSurface(surface,SDL_PIXELFORMAT_RGBA32)));
        memcpy(expected,world.pixels,bytes);
        CHECK(csb_v22_wide_hud_composite_page(&hud,&page,expected,bytes,width*4));
        for (int y=0;y<height;++y) for (int x=0;x<width;++x) {
            const uint8_t *e=expected+((size_t)y*width+x)*4;
            int sx,sy;
            const uint8_t *g=(uint8_t *)converted->pixels+(size_t)y*converted->pitch+x*4;
            if (memcmp(g,e,4)) {
                /* GPU interpolation is not exact this close to a boundary.
                 * It may only reach the neighbouring page pixel. */
                ++differs;
                CHECK(abs((g[0]+(g[2]/16)*256)-(e[0]+(e[2]/16)*256))<=1 &&
                      abs((g[1]+(g[2]%16)*256)-(e[1]+(e[2]%16)*256))<=1);
            }
            /* The strips stay over the source pixels the pointer selects. */
            if (csb_v22_wide_hud_hit(&hud,x,y,&sx,&sy)) {
                int px=e[0]+(e[2]/16)*256, py=e[1]+(e[2]%16)*256;
                CHECK(abs(px-sx*page.scale)<=page.scale && abs(py-sy*page.scale)<=page.scale);
            }
        }
        fprintf(stderr,"Enlarged page mismatches: %d\n",differs);
        CHECK((int64_t)differs*1000<(int64_t)width*height);
        CHECK(csb_v22_wide_sdl_capture(state,captured,bytes,width*4) &&
              !memcmp(captured,expected,bytes));
        page.scale=17;
        CHECK(!csb_v22_wide_sdl_compose_page(state,renderer,texture,&hud,indices,palette,
                                             &page,capture,&world));
        CHECK(csb_v22_wide_sdl_compose(state,renderer,texture,&hud,indices,palette,capture,&world));
        CHECK(csb_v22_wide_sdl_capture(state,captured,bytes,width*4) && captured[hud_at]==170);
    }
    palette[1][0]=64;
    CHECK(!csb_v22_wide_sdl_compose(state,renderer,texture,&hud,indices,palette,capture,&world));
    palette[1][0]=42;
    CHECK(!csb_v22_wide_sdl_compose(state,renderer,0,&hud,indices,palette,capture,&world));
    CHECK(!csb_v22_wide_sdl_capture(state,captured,bytes,width*4));
    csb_v22_wide_sdl_reset(state);
    CHECK(glIsTexture(texture)); /* SDL wrappers must not delete the producer texture. */
    result=mismatches ? 1 : 0;
fail:
    if (state) csb_v22_wide_sdl_reset(state);
    if (texture) glDeleteTextures(1,&texture);
    if (converted) SDL_DestroySurface(converted);
    if (surface) SDL_DestroySurface(surface);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    free(big); free(captured); free(expected); free(world.pixels); free(state);
    return result;
}
