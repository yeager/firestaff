#ifndef FIRESTAFF_M11_DM1_HDR_DISPLAY_H
#define FIRESTAFF_M11_DM1_HDR_DISPLAY_H

#include <SDL3/SDL.h>
#include <string.h>
#include "dm1_modern_scene.h"
#include "dm1_modern_hdr10.h"

/* The supported postprocessed linear scene is 896x544 within the 4x
 * canvas. Original artwork and all other owners use the SDR transfer. */
enum { M11_HDR_SCALE=4, M11_HDR_WIDTH=320*4, M11_HDR_HEIGHT=200*4 };

enum M11_HdrRequest { M11_HDR_OFF, M11_HDR_LINEAR, M11_HDR_PQ, M11_HDR_AUTO };

/* SDL_video.h lists live HDR state, SDR white and headroom on the
 * window. Only AUTO can change the default renderer on that evidence.
 * Explicit requests also support starting on SDR and moving later. */
static inline enum M11_HdrRequest m11_hdr_request(int backend,const char *requested,
    const char *driver,SDL_PropertiesID window)
{
    if (backend==1) return M11_HDR_OFF;
    if (requested) {
        if (!strcmp(requested,"pq")) return M11_HDR_PQ;
        if (!strcmp(requested,"1")) return M11_HDR_LINEAR;
        return M11_HDR_OFF;
    }
    if (backend!=0 || (driver && *driver) || !window ||
        !SDL_GetBooleanProperty(window,SDL_PROP_WINDOW_HDR_ENABLED_BOOLEAN,false))
        return M11_HDR_OFF;
    float white=SDL_GetFloatProperty(window,SDL_PROP_WINDOW_SDR_WHITE_LEVEL_FLOAT,0);
    float range=SDL_GetFloatProperty(window,SDL_PROP_WINDOW_HDR_HEADROOM_FLOAT,0);
    return isfinite(white) && white>0 && isfinite(range) && range>1 ? M11_HDR_AUTO : M11_HDR_OFF;
}

static inline int m11_hdr_native_fp16(SDL_PropertiesID props)
{
    const SDL_PixelFormat *formats=SDL_GetPointerProperty(
        props, SDL_PROP_RENDERER_TEXTURE_FORMATS_POINTER, NULL);
    if (formats) for (; *formats!=SDL_PIXELFORMAT_UNKNOWN; ++formats)
        if (*formats==SDL_PIXELFORMAT_RGBA64_FLOAT) return 1;
    return 0;
}

/* SDL 3.4 SDL_render.c UpdateHDRProperties refreshes white and
 * headroom when the window changes displays. A linear renderer
 * starts at 1 on SDR and can gain headroom without being recreated. */
static inline float m11_hdr_linear_range(SDL_PropertiesID props)
{
    if (!props || SDL_GetNumberProperty(props, SDL_PROP_RENDERER_OUTPUT_COLORSPACE_NUMBER, 0)
                   != SDL_COLORSPACE_SRGB_LINEAR) return 0;
    float white=SDL_GetFloatProperty(props, SDL_PROP_RENDERER_SDR_WHITE_POINT_FLOAT, 0);
    float headroom=SDL_GetFloatProperty(props, SDL_PROP_RENDERER_HDR_HEADROOM_FLOAT, 0);
    return isfinite(white) && white>0 && isfinite(headroom) && headroom>=1 ? headroom : 0;
}

static inline float m11_hdr_headroom(SDL_PropertiesID window,SDL_PropertiesID renderer)
{
    if (!window || !renderer ||
        !SDL_GetBooleanProperty(window,SDL_PROP_WINDOW_HDR_ENABLED_BOOLEAN,false) ||
        !SDL_GetBooleanProperty(renderer,SDL_PROP_RENDERER_HDR_ENABLED_BOOLEAN,false)) return 0;
    float range=m11_hdr_linear_range(renderer);
    return range>1 ? range : 0;
}

/* Keep standby on SDL's documented linear output backends. Vulkan in
 * SDL 3.4.14 SDL_render_vulkan.c:2193-2220 can fall back to the first
 * surface format even when the requested output property says linear. */
static inline int m11_hdr_keep_renderer(SDL_PropertiesID window,SDL_PropertiesID renderer,
                                        enum M11_HdrRequest request)
{
    if (request==M11_HDR_OFF || !window || !m11_hdr_linear_range(renderer) ||
        !m11_hdr_native_fp16(renderer)) return 0;
    const char *name=SDL_GetStringProperty(renderer,SDL_PROP_RENDERER_NAME_STRING,"");
    int documented=!strcmp(name,"direct3d11") || !strcmp(name,"direct3d12") || !strcmp(name,"metal");
    int active=m11_hdr_headroom(window,renderer)>1;
    /* Require both at automatic startup. Explicit requests retain the
     * previous active-output and standby options. */
    return request==M11_HDR_AUTO ? documented && active : documented || active;
}

/* SDL's linear renderer scales relative white (1.0) by its current
 * SDR white point. Applying that property here would scale twice. */
static inline int m11_hdr_encode(const unsigned char *canvas, const unsigned char *ownership,
                                const float *scene, float exposure, float headroom,
                                int brightness, uint16_t *pixels)
{
    if (!canvas || !scene || !pixels || !isfinite(exposure) || exposure<=0 ||
        !isfinite(headroom) || headroom<=1 || brightness<0 || brightness>200) return 0;
    float transfer[256], row[M11_HDR_WIDTH*4];
    for (int c=0;c<256;c++) {
        int value=c*brightness/100;
        transfer[c]=dm1_modern_srgb8_linear((uint8_t)(value>255?255:value));
    }
    const float sceneExposure=exposure*(brightness*0.01f);
    if (!isfinite(sceneExposure)) return 0;
    for (int y=0;y<M11_HDR_HEIGHT;y++) {
        const int v=y-33*M11_HDR_SCALE;
        for (int x=0;x<M11_HDR_WIDTH;x++) {
            float *out=row+4*x;
            if (brightness && x<224*M11_HDR_SCALE && v>=0 && v<136*M11_HDR_SCALE &&
                (!ownership || ownership[(v/M11_HDR_SCALE)*224+x/M11_HDR_SCALE]==1)) {
                dm1_modern_hdr_linear_rgb(scene+(v*224*M11_HDR_SCALE+x)*3,
                                          sceneExposure,headroom,out);
            } else {
                const unsigned char *src=canvas+4*(y*M11_HDR_WIDTH+x);
                for (int i=0;i<3;i++) out[i]=transfer[src[i]];
            }
            out[3]=1.0f;
        }
        /* D3D11/12 and Metal expose FP16 streaming textures. Avoid
         * negotiation of an emulated 8-bit texture by uploading FP16. */
        if (!SDL_ConvertPixelsAndColorspace(M11_HDR_WIDTH,1,
                SDL_PIXELFORMAT_RGBA128_FLOAT,SDL_COLORSPACE_SRGB_LINEAR,0,row,M11_HDR_WIDTH*16,
                SDL_PIXELFORMAT_RGBA64_FLOAT,SDL_COLORSPACE_SRGB_LINEAR,0,
                pixels+y*M11_HDR_WIDTH*4,M11_HDR_WIDTH*8)) return 0;
    }
    return 1;
}

/* Exactly the same nearest-neighbour taps as progressive composition.
 * Only authenticated scene owners may replace SDR pixels. The GL page
 * is upside down and its alpha marks source edge resolves done in SDR. */
static inline int m11_hdr_overlay(const unsigned char *canvas,int scale,
                                 const unsigned char *ownership,
                                 const Dm1ModernHdrPlane *scene,uint16_t *pixels)
{
    if (!canvas || !pixels || !ownership || !scene || !scene->pixels || !scene->valid ||
        scale<4 || scale>12 || scale%2 || scene->width<1 || scene->width%224 ||
        scene->brightness<50 || scene->brightness>150) return 0;
    int sample=scene->width/224;
    if (sample<4 || sample>scale || sample%2 || scene->height!=136*sample ||
        scene->capacity<(size_t)scene->width*scene->height) return 0;
    float linear[256];
    uint16_t lut[256];
    for (int i=0;i<256;i++) {
        int value=i*scene->brightness/100;
        linear[i]=dm1_modern_srgb8_linear((uint8_t)(value>255?255:value));
    }
    if (!SDL_ConvertPixelsAndColorspace(64,1,SDL_PIXELFORMAT_RGBA128_FLOAT,
        SDL_COLORSPACE_SRGB_LINEAR,0,linear,sizeof(linear),SDL_PIXELFORMAT_RGBA64_FLOAT,
        SDL_COLORSPACE_SRGB_LINEAR,0,lut,sizeof(lut))) return 0;
    int columns[224*12];
    for (int x=0;x<224*scale;x++) columns[x]=((2*x+1)*sample)/(2*scale);
    for (int y=0;y<200*scale;y++) {
        int v=y-33*scale;
        const uint16_t *row=NULL;
        if (v>=0 && v<136*scale) {
            int sy=scene->height-1-((2*v+1)*sample)/(2*scale);
            row=scene->pixels+4*sy*scene->width;
        }
        for (int x=0;x<320*scale;x++,canvas+=4,pixels+=4) {
            if (row && x<224*scale && ownership[(v/scale)*224+x/scale]==1) {
                const uint16_t *src=row+4*columns[x];
                if (src[3]==0x3c00) {
                    memcpy(pixels,src,8);
                    continue;
                }
            }
            for (int c=0;c<3;c++) pixels[c]=lut[canvas[c]];
            pixels[3]=0x3c00;
        }
    }
    return 1;
}

/* The GPU readback starts with the bottom row. Match that convention
 * on the CPU so the same SDL flip handles either rendering path. */
static inline int m11_hdr_lateral_encode(Dm1ModernHdrPlane *plane,const float *scene,
                                         float exposure)
{
    if (!plane || !plane->pixels || !scene || !isfinite(exposure) || exposure<=0 ||
        plane->width<=0 || plane->width>712*DM1_LATERAL_CPU_MAX_SCALE ||
        plane->height<=0 || plane->height>200*DM1_LATERAL_CPU_MAX_SCALE ||
        plane->capacity<(size_t)plane->width*plane->height ||
        plane->brightness<50 || plane->brightness>150 ||
        !isfinite(plane->headroom) || plane->headroom<=1) return 0;
    float row[712*DM1_LATERAL_CPU_MAX_SCALE*4];
    int width=plane->width;
    exposure*=plane->brightness*0.01f;
    if (!isfinite(exposure)) return 0;
    for (int y=0;y<plane->height;y++) {
        for (int x=0;x<width;x++) {
            dm1_modern_hdr_linear_rgb(scene,exposure,plane->headroom,row+x*4);
            row[x*4+3]=1.0f;
            scene+=3;
        }
        if (!SDL_ConvertPixelsAndColorspace(width,1,SDL_PIXELFORMAT_RGBA128_FLOAT,
            SDL_COLORSPACE_SRGB_LINEAR,0,row,width*16,SDL_PIXELFORMAT_RGBA64_FLOAT,
            SDL_COLORSPACE_SRGB_LINEAR,0,plane->pixels+(plane->height-1-y)*width*4,width*8))
            return 0;
    }
    return 1;
}
#endif
