/* Compare the real Modern presenter against its texture-limited fallback.
 * The driver supplies authenticated VDC/VCE state from a private dungeon capture. */
#include "render_sdl_m11.h"
#include "theron_v1_vdc_vce_frame.h"
#include "theron_v1_viewport_native_frame.h"
#include <SDL3/SDL.h>
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int limit, rejected, small;
SDL_Texture *__real_SDL_CreateTexture(SDL_Renderer *, SDL_PixelFormat,
                                     SDL_TextureAccess, int, int);
SDL_Texture *__wrap_SDL_CreateTexture(SDL_Renderer *r, SDL_PixelFormat f,
                                     SDL_TextureAccess a, int w, int h)
{
    if (limit && (w>limit || h>limit)) { ++rejected; return NULL; }
    if (limit && w<=limit && h<=limit) ++small;
    return __real_SDL_CreateTexture(r,f,a,w,h);
}

static int compare(Theron_V1_Viewport *vp, int filter, int width, int height)
{
    uint8_t palette[256][3]={{0}};
    for (unsigned i=0;i<vp->host_palette_source_count;i++) {
        uint32_t color=vp->palette.entries[vp->host_palette_source_indices[i]].rgba;
        palette[i][0]=(uint8_t)(color>>16);
        palette[i][1]=(uint8_t)(color>>8);
        palette[i][2]=(uint8_t)color;
    }
    if (M11_Render_InitWithWindowMode(800,450,M11_SCALE_FIT,
            M11_WINDOW_MODE_WINDOWED)!=M11_RENDER_OK) return 77;
    M11_Render_SetModernPresentationActive(1);
    assert(M11_Render_SetIndexedPaletteRgb8(palette)==M11_RENDER_OK);
    assert(M11_Render_SetScaleFilter(filter)==M11_RENDER_OK);
    SDL_Renderer *r=M11_Render_GetRenderer(); assert(r);
    rejected=small=0; limit=400;
    assert(M11_Render_PresentIndexedToResolution(vp->fb.data,vp->fb.w,vp->fb.h,
                                               width,height)==M11_RENDER_OK);
    assert(rejected>0 && small>0);
    SDL_Surface *tiled=SDL_RenderReadPixels(r,NULL); assert(tiled);
    limit=0;
    assert(M11_Render_PresentIndexedToResolution(vp->fb.data,vp->fb.w,vp->fb.h,
                                               width,height)==M11_RENDER_OK);
    SDL_Surface *normal=SDL_RenderReadPixels(r,NULL); assert(normal);
    assert(tiled->w==normal->w && tiled->h==normal->h);
    SDL_Surface *a=SDL_ConvertSurface(tiled,SDL_PIXELFORMAT_RGBA32);
    SDL_Surface *b=SDL_ConvertSurface(normal,SDL_PIXELFORMAT_RGBA32); assert(a && b);
    for(int y=0;y<a->h;y++)
        assert(!memcmp((uint8_t*)a->pixels+y*a->pitch,
                       (uint8_t*)b->pixels+y*b->pitch,a->w*4));
    SDL_DestroySurface(a); SDL_DestroySurface(b);
    SDL_DestroySurface(tiled); SDL_DestroySurface(normal);
    M11_Render_Shutdown();
    return 0;
}

int main(void)
{
    static Theron_V1_VdcDevice vdc;
    static TheronV1VcePalettePorts vce;
    static uint32_t pixels[320u*200u];
    uint8_t words[1024],registers[8];
    const unsigned indices[]={5,7,8,9};
    theron_v1_vdc_device_init(&vdc); theron_v1_vce_palette_init(&vce);
    if (fread(vdc.vram,1,sizeof vdc.vram,stdin)!=sizeof vdc.vram ||
        fread(vdc.sat,1,sizeof vdc.sat,stdin)!=sizeof vdc.sat ||
        fread(words,1,sizeof words,stdin)!=sizeof words ||
        fread(registers,1,sizeof registers,stdin)!=sizeof registers ||
        fgetc(stdin)!=EOF || ferror(stdin)) return 1;
    for (unsigned i=0;i<512;i++)
        vce.colors[i]=(uint16_t)(words[2*i]|((unsigned)words[2*i+1]<<8));
    for (unsigned i=0;i<4;i++)
        vdc.ports.registers[indices[i]]=(uint16_t)(registers[2*i]|
            ((unsigned)registers[2*i+1]<<8));
    Theron_V1_Viewport vp={0}; vp.initialized=1; vp.fb.data=malloc(1);
    if (!vp.fb.data) return 1;
    int result=1;
    const unsigned widths[]={320,256}, heights[]={200,232};
    for (unsigned i=0;i<2;i++) {
        if (!theron_v1_vdc_vce_render_frame(&vdc,&vce,vdc.ports.registers[7],
            vdc.ports.registers[8],widths[i],heights[i],pixels,widths[i],64000) ||
            !theron_vp_publish_native_scanout(&vp,pixels,widths[i],64000,
                                             widths[i],heights[i])) {
            result=1;
            goto done;
        }
        result=compare(&vp,M11_SCALE_FILTER_NEAREST,641,361);
        if (result) goto done;
        result=compare(&vp,M11_SCALE_FILTER_LINEAR,641,361);
        if (result) goto done;
        /* Exercise the largest Modern target with a forced small texture
         * limit and a smaller window, including both filtering modes. */
        result=compare(&vp,M11_SCALE_FILTER_NEAREST,7680,2160);
        if (result) goto done;
        result=compare(&vp,M11_SCALE_FILTER_LINEAR,7680,2160);
        if (result) goto done;
    }
    puts("Authenticated Theron scanout matches tiled Modern presentation");
done:
    free(vp.fb.data);
    return result;
}
